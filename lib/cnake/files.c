#include <krad/io/dir.h>
#include "sha256.c"

static void hash(char *str, uint8_t *dat, size_t sz) {
  static uint8_t h4sh[32];
  static char str3[3];
  static SHA256_CTX ctx;
  sha256_init(&ctx);
  sha256_update(&ctx, dat, sz);
  sha256_final(&ctx, h4sh);
  for (int i = 0; i < 32; i++) {
    snprintf(str3, 3, "%02x", h4sh[i]);
    str[i * 2] = str3[0];
    str[(i * 2) + 1] = str3[1];
  }
}

int file_scan(char *path, size_t sz) {
  uint8_t *data;
  kr_file2 *file;
  kr_file2_info info;
  kr_fs_setup setup;
  kr_file_set *fs;
  sz = strlen(path);
  if (!kr_file2_exists(path, sz)) {
    printf("Doesn't exist %s\n", path);
    return 1;
  }
  setup.nfiles = 1;
  setup.user = NULL;
  setup.event_cb = NULL;
  fs = kr_file_set_create(&setup);
  if (!fs) {
    printf("this fs didn't create\n");
    return 1;
  }
  file = kr_file2_open(fs, path, sz);
  if (!file) {
    printf("Can't open %s\n", path);
    return kr_file_set_destroy(fs);
  }
  data = kr_file2_get_data(file);
  if (data && !kr_file2_get_info(file, &info)) {
    static char hashstr[64];
    hash(hashstr, data, info.sz);
    printf("%0*lu %*s  %*s\n", 13, info.sz, 64, hashstr, sz, path);
    data_scan(data, info.sz);
  }
  return kr_file_set_destroy(fs);
}

int path_scan(char *path, size_t sz) {
  int ret;
  FTS *fs;
  FTSENT *n;
  char *paths[] = { path, NULL };
  fs = fts_open(paths, FTS_PHYSICAL, NULL);
  if (!fs) return 1;
  for (;;) {
    n = fts_read(fs);
    if (!n) break;
    if (n->fts_info == FTS_F) file_scan(n->fts_path, strlen(n->fts_path));
  }
  ret = fts_close(fs);
  return ret;
}

int cwd_scan() {
  static char cwd_path[4096];
  char *cwd = getcwd(cwd_path, sizeof(cwd_path));
  if (!cwd) exit(1);
  return path_scan(cwd, strlen(cwd));
}

int cnacs() {
  char *cdr = "/c";
  if (kr_dir_exists(cdr)) return path_scan(cdr, strlen(cdr));
  return cwd_scan();
}

void cnapi() {
  write(1, "kthxbay\n", 8);
  exit(0);
}
