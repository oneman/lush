#include "types_to_text.h"

#include <krad/util/util.h>
int kr_pipewire_info_to_text(char *text, void *info, int max) {
  int res;
  res = info_to_text(text, info, max, KR_KR_PIPEWIRE_INFO_META_INFO);
  return res;
}

int kr_pipewire_path_info_to_text(char *text, void *info, int max) {
  int res;
  res = info_to_text(text, info, max, KR_KR_PIPEWIRE_PATH_INFO_META_INFO);
  return res;
}

