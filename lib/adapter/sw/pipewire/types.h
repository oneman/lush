#if !defined(_adapter_sw_pipewire_types_H)
# define _adapter_sw_pipewire_types_H (1)

#include <inttypes.h>

typedef enum {
  KR_PIPEWIRE_INPUT = 1,
  KR_PIPEWIRE_OUTPUT
} kr_pipewire_direction;

typedef enum {
  KR_PIPEWIRE_OFFLINE,
  KR_PIPEWIRE_ONLINE
} kr_pipewire_state;

typedef struct {
  char client_name[64];
  char remote_name[64]; /* opt */
  kr_pipewire_state state; /* opt */
  uint32_t sample_rate; /* opt */
  uint32_t period_size; /* opt */
  uint32_t xruns; /* opt */
  uint64_t frames; /* opt */
} kr_pipewire_info;

typedef struct {
  char name[64];
  int channels;
  kr_pipewire_direction direction;
} kr_pipewire_path_info;

#include "gen/types_to_ebml.h"
#include "gen/types_from_ebml.h"
#include "gen/types_to_text.h"
#include "gen/types_to_json.h"
#include "gen/types_from_json.h"
#include "gen/types_helpers.h"

#endif
