#include "ws_client.h"
#include "controls.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "WS_CLIENT";
static esp_websocket_client_handle_t client = NULL;

static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
  esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;

  switch (event_id)
  {
  case WEBSOCKET_EVENT_CONNECTED:
    ESP_LOGI(TAG, "⚡ Connected to Laptop WebSocket Relay Server!");
    break;

  case WEBSOCKET_EVENT_DISCONNECTED:
    ESP_LOGW(TAG, "⚠️ Disconnected from WebSocket Server");
    break;

  case WEBSOCKET_EVENT_DATA:
    if (data->data_len > 0)
    {
      // Parse incoming JSON payload
      cJSON *root = cJSON_ParseWithLength(data->data_ptr, data->data_len);
      if (root)
      {
        cJSON *type = cJSON_GetObjectItem(root, "type");
        if (type && type->valuestring && strcmp(type->valuestring, "INPUT") == 0)
        {
          cJSON *btn = cJSON_GetObjectItem(root, "button");
          cJSON *state = cJSON_GetObjectItem(root, "state");

          if (btn && state && btn->valuestring && state->valuestring)
          {
            bool is_down = (strcmp(state->valuestring, "DOWN") == 0);

            if (strcmp(btn->valuestring, "JUMP") == 0)
            {
              controls_set_net_jump(is_down);
            }
            else if (strcmp(btn->valuestring, "CROUCH") == 0)
            {
              controls_set_net_crouch(is_down);
            }
          }
        }
        cJSON_Delete(root);
      }
    }
    break;

  case WEBSOCKET_EVENT_ERROR:
    ESP_LOGE(TAG, "WebSocket Error encountered");
    break;
  }
}

void ws_client_start(void)
{
  esp_websocket_client_config_t ws_cfg = {
      .uri = WS_SERVER_URI,
      .reconnect_timeout_ms = 2000,
      .network_timeout_ms = 5000,
  };

  ESP_LOGI(TAG, "Connecting WebSocket Client to %s...", WS_SERVER_URI);
  client = esp_websocket_client_init(&ws_cfg);
  esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)client);
  esp_websocket_client_start(client);
}