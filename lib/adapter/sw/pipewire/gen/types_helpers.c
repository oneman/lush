#include "types_helpers.h"

#include <krad/util/util.h>
int str_to_kr_pipewire_direction(char *str) {
  return str_to_enum(KR_KR_PIPEWIRE_DIRECTION_META_INFO, str);
}

char *kr_pipewire_direction_to_str(int val) {
  return enum_to_str(KR_KR_PIPEWIRE_DIRECTION_META_INFO, val);
}

int str_to_kr_pipewire_state(char *str) {
  return str_to_enum(KR_KR_PIPEWIRE_STATE_META_INFO, str);
}

char *kr_pipewire_state_to_str(int val) {
  return enum_to_str(KR_KR_PIPEWIRE_STATE_META_INFO, val);
}

int kr_pipewire_info_init(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_INFO_META_INFO, 1);
  return res;
}

int kr_pipewire_info_valid(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_INFO_META_INFO, 2);
  return res;
}

int kr_pipewire_info_random(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_INFO_META_INFO, 3);
  return res;
}

int kr_pipewire_info_patch_path(kr_patch *patch, kr_path *path) {
  int res;
  res = patch_path(patch, path, KR_KR_PIPEWIRE_INFO_META_INFO);
  return res;
}

int kr_pipewire_info_diff(kr_diffset *diffset, void *info1, void *info2) {
  int res;
  res = info_diff(diffset, info1, info2, KR_KR_PIPEWIRE_INFO_META_INFO);
  return res;
}

int kr_pipewire_path_info_init(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_PATH_INFO_META_INFO, 1);
  return res;
}

int kr_pipewire_path_info_valid(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_PATH_INFO_META_INFO, 2);
  return res;
}

int kr_pipewire_path_info_random(void *info) {
  int res;
  res = info_helpers(info, KR_KR_PIPEWIRE_PATH_INFO_META_INFO, 3);
  return res;
}

int kr_pipewire_path_info_patch_path(kr_patch *patch, kr_path *path) {
  int res;
  res = patch_path(patch, path, KR_KR_PIPEWIRE_PATH_INFO_META_INFO);
  return res;
}

int kr_pipewire_path_info_diff(kr_diffset *diffset, void *info1, void *info2) {
  int res;
  res = info_diff(diffset, info1, info2, KR_KR_PIPEWIRE_PATH_INFO_META_INFO);
  return res;
}

