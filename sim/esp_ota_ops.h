#pragma once
struct esp_partition_t{char label[17];};inline const esp_partition_t*esp_ota_get_running_partition(){static esp_partition_t p{"app0"};return &p;}
inline int esp_ota_mark_app_valid_cancel_rollback() { return 0; }
