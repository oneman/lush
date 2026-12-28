#include "types_to_ebml.h"

#include <krad/util/util.h>
int kr_pipewire_info_pack_ebml(kr_ebml *ebml, void *info) {
  int res;
  res = info_pack_unpack_ebml(ebml, info, KR_KR_PIPEWIRE_INFO_META_INFO, 0);
  return res;
}

int kr_pipewire_path_info_pack_ebml(kr_ebml *ebml, void *info) {
  int res;
  res = info_pack_unpack_ebml(ebml, info, KR_KR_PIPEWIRE_PATH_INFO_META_INFO, 0);
  return res;
}

