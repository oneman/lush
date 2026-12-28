#include "types_to_json.h"

#include <krad/util/util.h>
int kr_pipewire_info_pack_json(char *json, void *info, int max) {
  int res;
  res = info_pack_json(json, info, max, KR_KR_PIPEWIRE_INFO_META_INFO);
  return res;
}

int kr_pipewire_path_info_pack_json(char *json, void *info, int max) {
  int res;
  res = info_pack_json(json, info, max, KR_KR_PIPEWIRE_PATH_INFO_META_INFO);
  return res;
}

