#if !defined(_adapter_sw_pipewire_pipewire_H)
# define _adapter_sw_pipewire_pipewire_H (1)

#include <krad/adapter/adapter.h>
#include <krad/audio/audio.h>
#include <krad/app/debug.h>
#include "types.h"

int kr_pipewire_lctl(kr_adapter_path *, kr_patchset *);
int kr_pipewire_unlink(kr_adapter_path *);
int kr_pipewire_link(kr_adapter *, kr_adapter_path *);
int kr_pipewire_ctl(kr_adapter *, kr_patchset *);
int kr_pipewire_close(kr_adapter *);
int kr_pipewire_open(kr_adapter *);

#endif
