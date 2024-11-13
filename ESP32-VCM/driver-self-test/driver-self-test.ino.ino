#include <driver/twai.h> // TWAI driver for CAN on ESP32
// #include <FreeRTOS.h>
// #include <task.h>
// #include <semphr.h>

#define NO_OF_MSGS 100
#define NO_OF_ITERS 3
#define TX_GPIO_NUM GPIO_NUM_5 // Set appropriate GPIO pin for TX
#define RX_GPIO_NUM GPIO_NUM_4 // Set appropriate GPIO pin for RX
#define MSG_ID 0x555 // CAN message ID

// TWAI configurations
twai_timing_config_t t_config = TWAI_TIMING_CONFIG_25KBITS();
twai_filter_config_t f_config = {
  .acceptance_code = (MSG_ID << 21),
  .acceptance_mask = ~(TWAI_STD_ID_MASK << 21),
  .single_filter = true
};
twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(TX_GPIO_NUM, RX_GPIO_NUM, TWAI_MODE_NO_ACK);

// FreeRTOS Semaphores
SemaphoreHandle_t tx_sem;
SemaphoreHandle_t rx_sem;
SemaphoreHandle_t ctrl_sem;
SemaphoreHandle_t done_sem;

void setup() {
  Serial.begin(115200);

  // Create semaphores
  tx_sem = xSemaphoreCreateBinary();
  rx_sem = xSemaphoreCreateBinary();
  ctrl_sem = xSemaphoreCreateBinary();
  done_sem = xSemaphoreCreateBinary();

  // Install the TWAI driver
  if (twai_driver_install(&g_config, &t_config, &f_config) == ESP_OK) {
    Serial.println("TWAI driver installed");
  } else {
    Serial.println("Failed to install TWAI driver");
    return;
  }

  // Create FreeRTOS tasks
  xTaskCreatePinnedToCore(twai_control_task, "TWAI_ctrl", 4096, NULL, 10, NULL, tskNO_AFFINITY);
  xTaskCreatePinnedToCore(twai_receive_task, "TWAI_rx", 4096, NULL, 9, NULL, tskNO_AFFINITY);
  xTaskCreatePinnedToCore(twai_transmit_task, "TWAI_tx", 4096, NULL, 8, NULL, tskNO_AFFINITY);

  // Start the control task
  xSemaphoreGive(ctrl_sem);

  // Wait for all iterations and tasks to complete
  xSemaphoreTake(done_sem, portMAX_DELAY);

  // Uninstall TWAI driver
  twai_driver_uninstall();
  Serial.println("TWAI driver uninstalled");

  // Clean up semaphores
  vSemaphoreDelete(tx_sem);
  vSemaphoreDelete(rx_sem);
  vSemaphoreDelete(ctrl_sem);
  vSemaphoreDelete(done_sem);
}

void twai_transmit_task(void *arg) {
  twai_message_t tx_msg;
  tx_msg.identifier = MSG_ID;
  tx_msg.data_length_code = 1;
  tx_msg.self = 1;

  for (int iter = 0; iter < NO_OF_ITERS; iter++) {
    xSemaphoreTake(tx_sem, portMAX_DELAY);
    for (int i = 0; i < NO_OF_MSGS; i++) {
      tx_msg.data[0] = i;
      if (twai_transmit(&tx_msg, portMAX_DELAY) == ESP_OK) {
        Serial.printf("Message %d transmitted\n", i);
      } else {
        Serial.println("Failed to transmit message");
      }
      vTaskDelay(pdMS_TO_TICKS(10)); // Simulate delay
    }
  }
  vTaskDelete(NULL);
}

void twai_receive_task(void *arg) {
  twai_message_t rx_message;
  for (int iter = 0; iter < NO_OF_ITERS; iter++) {
    xSemaphoreTake(rx_sem, portMAX_DELAY);
    for (int i = 0; i < NO_OF_MSGS; i++) {
      if (twai_receive(&rx_message, portMAX_DELAY) == ESP_OK) {
        Serial.printf("Message received - Data = %d\n", rx_message.data[0]);
      } else {
        Serial.println("Failed to receive message");
      }
    }
    xSemaphoreGive(ctrl_sem); // Notify control task
  }
  vTaskDelete(NULL);
}

void twai_control_task(void *arg) {
  xSemaphoreTake(ctrl_sem, portMAX_DELAY);
  for (int iter = 0; iter < NO_OF_ITERS; iter++) {
    if (twai_start() == ESP_OK) {
      Serial.println("TWAI driver started");
    } else {
      Serial.println("Failed to start TWAI driver");
      vTaskDelete(NULL);
    }

    xSemaphoreGive(rx_sem); // Start receiving task
    xSemaphoreGive(tx_sem); // Start transmitting task
    xSemaphoreTake(ctrl_sem, portMAX_DELAY); // Wait for tasks to finish iteration

    if (twai_stop() == ESP_OK) {
      Serial.println("TWAI driver stopped");
    } else {
      Serial.println("Failed to stop TWAI driver");
    }

    vTaskDelay(pdMS_TO_TICKS(100)); // Small delay between iterations
  }
  xSemaphoreGive(done_sem); // Indicate all iterations are complete
  vTaskDelete(NULL);
}

void loop() {
  // Empty loop since everything is handled in tasks
}
