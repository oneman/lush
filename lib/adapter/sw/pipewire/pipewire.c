#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <pipewire/pipewire.h>
#include <pipewire/filter.h>
#include <spa/utils/result.h>
#include <krad/mem/pool.h>
#include <krad/mixer/types.h>
#include "pipewire.h"

#define KR_PIPEWIRE_NPATHS 64
#define KR_PIPEWIRE_CONNECT_SEC 3

/* One filter node carries every path, so that all inputs are written to the
 * mixer and all outputs read from it within a single graph cycle. */

typedef struct {
  struct pw_thread_loop *loop;
  struct pw_context *context;
  struct pw_core *core;
  struct pw_filter *filter;
  struct spa_hook core_listener;
  struct spa_hook filter_listener;
  uint64_t xrun;
  kr_pool *path_pool;
  float silence[KR_MXR_PERIOD_MAX];
  float discard[KR_MXR_PERIOD_MAX];
} kr_pipewire;

typedef struct {
  int ready;
  kr_pipewire *pw;
  kr_adapter_path *adapter_path;
  kr_pipewire_path_info *info;
  int is_input;
  void *ports[KR_MXR_MAX_CHANNELS];
} kr_pipewire_path;

static void path_process(kr_pipewire *pw, kr_pipewire_path *path, int nframes,
 int rate) {
  int c;
  int ret;
  float *buf;
  float *bufs[KR_MXR_MAX_CHANNELS];
  kr_audio audio;
  memset(&audio, 0, sizeof(audio));
  audio.channels = path->info->channels;
  audio.count = nframes;
  audio.rate = rate;
  for (c = 0; c < audio.channels; c++) {
    /* Ports have no buffer until something is connected to them */
    buf = pw_filter_get_dsp_buffer(path->ports[c], nframes);
    bufs[c] = buf;
    if (!buf) buf = path->is_input ? pw->silence : pw->discard;
    audio.samples[c] = buf;
  }
  if (path->is_input) {
    path->adapter_path->write(path->adapter_path->user, (kr_av *)&audio);
    return;
  }
  ret = path->adapter_path->read(path->adapter_path->user, (kr_av *)&audio);
  if (ret == 0) return;
  for (c = 0; c < audio.channels; c++) {
    if (bufs[c]) memset(bufs[c], 0, nframes * sizeof(float));
  }
}

static void handle_process(void *user, struct spa_io_position *position) {
  int i;
  int nframes;
  int input;
  kr_adapter *adapter;
  kr_pipewire *pw;
  kr_pipewire_info *info;
  kr_pipewire_path *path;
  adapter = (kr_adapter *)user;
  pw = (kr_pipewire *)adapter->handle;
  info = &adapter->info->pipewire;
  if (!position || position->clock.duration > KR_MXR_PERIOD_MAX) return;
  nframes = position->clock.duration;
  if (nframes < 1) return;
  info->period_size = nframes;
  info->sample_rate = position->clock.rate.denom;
  if (position->clock.xrun != pw->xrun) {
    pw->xrun = position->clock.xrun;
    info->xruns++;
  }
  for (input = 1; input >= 0; input--) {
    i = 0;
    while ((path = kr_pool_iterate_active(pw->path_pool, &i))) {
      if (!__atomic_load_n(&path->ready, __ATOMIC_ACQUIRE)) continue;
      if (path->is_input != input) continue;
      path_process(pw, path, nframes, info->sample_rate);
    }
  }
  info->frames += nframes;
}

static void handle_state(void *user, enum pw_filter_state old,
 enum pw_filter_state state, const char *error) {
  kr_adapter *adapter;
  kr_pipewire *pw;
  adapter = (kr_adapter *)user;
  pw = (kr_pipewire *)adapter->handle;
  if (state == PW_FILTER_STATE_ERROR) {
    printke("PipeWire: %s", error ? error : "filter error");
  }
  if (state == PW_FILTER_STATE_PAUSED || state == PW_FILTER_STATE_STREAMING) {
    adapter->info->pipewire.state = KR_PIPEWIRE_ONLINE;
  } else {
    adapter->info->pipewire.state = KR_PIPEWIRE_OFFLINE;
  }
  pw_thread_loop_signal(pw->loop, false);
}

static void handle_core_error(void *user, uint32_t id, int seq, int res,
 const char *message) {
  kr_adapter *adapter;
  adapter = (kr_adapter *)user;
  printke("PipeWire: core error: %s (%s)", message, spa_strerror(res));
  if (id == PW_ID_CORE && res == -EPIPE) {
    adapter->info->pipewire.state = KR_PIPEWIRE_OFFLINE;
  }
}

static const struct pw_core_events core_events = {
  PW_VERSION_CORE_EVENTS,
  .error = handle_core_error
};

static const struct pw_filter_events filter_events = {
  PW_VERSION_FILTER_EVENTS,
  .state_changed = handle_state,
  .process = handle_process
};

static struct pw_loop *data_loop_get(kr_pipewire *pw) {
#if PW_CHECK_VERSION(1, 1, 0)
  return pw_filter_get_data_loop(pw->filter);
#else
  return pw_data_loop_get_loop(pw_context_get_data_loop(pw->context));
#endif
}

static int barrier(struct spa_loop *loop, bool async, uint32_t seq,
 const void *data, size_t size, void *user) {
  return 0;
}

/* Returns once the data thread is between cycles, so it can no longer be using
 * a path that was marked not ready. The thread loop must be locked. Do not hold
 * the data thread instead: pw_filter waits on it to add and remove ports. */
static void data_thread_sync(kr_pipewire *pw) {
  struct pw_loop *loop;
  loop = data_loop_get(pw);
  if (loop) pw_loop_invoke(loop, barrier, 0, NULL, 0, true, NULL);
}

static void ports_remove(kr_pipewire_path *path) {
  int c;
  for (c = 0; c < KR_MXR_MAX_CHANNELS; c++) {
    if (!path->ports[c]) continue;
    pw_filter_remove_port(path->ports[c]);
    path->ports[c] = NULL;
  }
}

static int ports_add(kr_pipewire *pw, kr_pipewire_path *path) {
  int c;
  const char *channel;
  struct pw_properties *props;
  for (c = 0; c < path->info->channels; c++) {
    channel = path->info->channels == 1 ? "MONO" : c == 0 ? "FL" : "FR";
    props = pw_properties_new(PW_KEY_FORMAT_DSP, "32 bit float mono audio",
     PW_KEY_AUDIO_CHANNEL, channel, NULL);
    if (props) {
      pw_properties_setf(props, PW_KEY_PORT_NAME, "%s_%s", path->info->name,
       channel);
      path->ports[c] = pw_filter_add_port(pw->filter,
       path->is_input ? PW_DIRECTION_INPUT : PW_DIRECTION_OUTPUT,
       PW_FILTER_PORT_FLAG_MAP_BUFFERS, sizeof(void *), props, NULL, 0);
    }
    if (!path->ports[c]) {
      ports_remove(path);
      return -1;
    }
  }
  return 0;
}

static int client_connect(kr_adapter *adapter) {
  int ret;
  kr_pipewire *pw;
  kr_pipewire_info *info;
  struct pw_properties *props;
  pw = (kr_pipewire *)adapter->handle;
  info = &adapter->info->pipewire;
  props = NULL;
  if (info->remote_name[0]) {
    props = pw_properties_new(PW_KEY_REMOTE_NAME, info->remote_name, NULL);
  }
  pw->core = pw_context_connect(pw->context, props, 0);
  if (!pw->core) {
    printke("PipeWire: could not connect: %s", strerror(errno));
    return -1;
  }
  pw_core_add_listener(pw->core, &pw->core_listener, &core_events, adapter);
  props = pw_properties_new(PW_KEY_NODE_NAME, info->client_name,
   PW_KEY_NODE_DESCRIPTION, info->client_name,
   PW_KEY_MEDIA_TYPE, "Audio",
   PW_KEY_MEDIA_CATEGORY, "Filter",
   PW_KEY_MEDIA_ROLE, "Production",
   /* The mixer runs off this node, connected or not */
   PW_KEY_NODE_ALWAYS_PROCESS, "true",
   PW_KEY_NODE_WANT_DRIVER, "true", NULL);
  if (!props) return -1;
  pw_properties_setf(props, PW_KEY_NODE_RATE, "1/%d", KR_MXR_SRATE_DEF);
  pw_properties_setf(props, PW_KEY_NODE_LATENCY, "%d/%d", KR_MXR_PERIOD_DEF,
   KR_MXR_SRATE_DEF);
  pw->filter = pw_filter_new(pw->core, info->client_name, props);
  if (!pw->filter) return -1;
  pw_filter_add_listener(pw->filter, &pw->filter_listener, &filter_events,
   adapter);
  ret = pw_filter_connect(pw->filter, PW_FILTER_FLAG_RT_PROCESS, NULL, 0);
  if (ret < 0) {
    printke("PipeWire: filter connect: %s", spa_strerror(ret));
    return -1;
  }
  while (info->state != KR_PIPEWIRE_ONLINE) {
    if (pw_filter_get_state(pw->filter, NULL) == PW_FILTER_STATE_ERROR
     || pw_thread_loop_timed_wait(pw->loop, KR_PIPEWIRE_CONNECT_SEC) != 0) {
      printke("PipeWire: filter did not start");
      return -1;
    }
  }
  return 0;
}

int kr_pipewire_lctl(kr_adapter_path *path, kr_patchset *patchset) {
  return -1;
}

int kr_pipewire_ctl(kr_adapter *adapter, kr_patchset *patchset) {
  return -1;
}

int kr_pipewire_unlink(kr_adapter_path *path) {
  kr_pipewire *pw;
  kr_pipewire_path *pw_path;
  pw_path = (kr_pipewire_path *)path->handle;
  pw = pw_path->pw;
  pw_thread_loop_lock(pw->loop);
  __atomic_store_n(&pw_path->ready, 0, __ATOMIC_RELEASE);
  data_thread_sync(pw);
  ports_remove(pw_path);
  kr_pool_release(pw->path_pool, pw_path);
  path->handle = NULL;
  pw_thread_loop_unlock(pw->loop);
  return 0;
}

int kr_pipewire_link(kr_adapter *adapter, kr_adapter_path *path) {
  int ret;
  kr_pipewire *pw;
  kr_pipewire_path *pw_path;
  kr_pipewire_path_info *info;
  pw = (kr_pipewire *)adapter->handle;
  if (path->info->type == KR_PIPEWIRE_IN) {
    info = &path->info->pipewire_in;
  } else {
    info = &path->info->pipewire_out;
  }
  info->name[sizeof(info->name) - 1] = '\0';
  if (info->channels < 1 || info->channels > KR_MXR_MAX_CHANNELS) {
    printke("PipeWire: %d channels not supported", info->channels);
    return -1;
  }
  if (adapter->info->pipewire.state != KR_PIPEWIRE_ONLINE) {
    printke("PipeWire: not creating ports, server is offline");
    return -1;
  }
  /* Released paths are never ready, so this one is ignored until it is */
  pw_path = kr_pool_slice(pw->path_pool);
  if (!pw_path) return -1;
  memset(pw_path, 0, sizeof(*pw_path));
  pw_path->pw = pw;
  pw_path->adapter_path = path;
  pw_path->info = info;
  pw_path->is_input = path->info->type == KR_PIPEWIRE_IN;
  pw_thread_loop_lock(pw->loop);
  ret = ports_add(pw, pw_path);
  if (ret == 0) {
    path->handle = pw_path;
    __atomic_store_n(&pw_path->ready, 1, __ATOMIC_RELEASE);
  } else {
    printke("PipeWire: could not add ports for %s", info->name);
    kr_pool_release(pw->path_pool, pw_path);
  }
  pw_thread_loop_unlock(pw->loop);
  return ret;
}

int kr_pipewire_close(kr_adapter *adapter) {
  kr_pipewire *pw;
  kr_pipewire_info *info;
  pw = (kr_pipewire *)adapter->handle;
  info = &adapter->info->pipewire;
  if (!pw) return 0;
  if (pw->loop) pw_thread_loop_stop(pw->loop);
  if (pw->filter) pw_filter_destroy(pw->filter);
  if (pw->core) pw_core_disconnect(pw->core);
  if (pw->context) pw_context_destroy(pw->context);
  if (pw->loop) pw_thread_loop_destroy(pw->loop);
  printk("PipeWire: closed after %"PRIu64" frames, %u xruns", info->frames,
   info->xruns);
  info->state = KR_PIPEWIRE_OFFLINE;
  adapter->handle = NULL;
  kr_pool_destroy(pw->path_pool);
  return 0;
}

int kr_pipewire_open(kr_adapter *adapter) {
  int ret;
  kr_pipewire *pw;
  kr_pipewire_info *info;
  kr_pool *pool;
  kr_pool_setup setup;
  info = &adapter->info->pipewire;
  info->client_name[sizeof(info->client_name) - 1] = '\0';
  info->remote_name[sizeof(info->remote_name) - 1] = '\0';
  info->state = KR_PIPEWIRE_OFFLINE;
  info->xruns = 0;
  info->frames = 0;
  memset(&setup, 0, sizeof(setup));
  setup.size = sizeof(kr_pipewire_path);
  setup.slices = KR_PIPEWIRE_NPATHS;
  setup.overlay_sz = sizeof(kr_pipewire);
  pool = kr_pool_create(&setup);
  if (!pool) return -1;
  pw = kr_pool_overlay_get(pool);
  memset(pw, 0, sizeof(*pw));
  pw->path_pool = pool;
  adapter->handle = pw;
  pw_init(NULL, NULL);
  ret = -1;
  pw->loop = pw_thread_loop_new("kr_pipewire", NULL);
  if (pw->loop) {
    pw->context = pw_context_new(pw_thread_loop_get_loop(pw->loop), NULL, 0);
  }
  if (pw->context && pw_thread_loop_start(pw->loop) == 0) {
    pw_thread_loop_lock(pw->loop);
    ret = client_connect(adapter);
    pw_thread_loop_unlock(pw->loop);
  }
  if (ret != 0) {
    kr_pipewire_close(adapter);
    return -1;
  }
  printk("PipeWire: opened %s", info->client_name);
  return 0;
}
