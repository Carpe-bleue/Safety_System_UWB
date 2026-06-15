/*
 * ESP32 + micro-ROS over WiFi (UDP4) with fake UWB data.
 *
 * Publishes:
 *   - uwb_distances (std_msgs/msg/Float32)
 *   - uwb_commands  (std_msgs/msg/String)
 */

#include <Arduino.h>
#include <WiFi.h>

#include <micro_ros_platformio.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>

#include <std_msgs/msg/float32.h>
#include <std_msgs/msg/string.h>

#define WIFI_SSID "Nautilus"
#define WIFI_PASSWORD "swarmuwb"

#define AGENT_PORT 8888

#define PUBLISH_PERIOD_MS 200

static rcl_allocator_t allocator;
static rclc_support_t support;
static rcl_node_t node;
static rcl_timer_t timer;
static rclc_executor_t executor;

static rcl_publisher_t distances_pub;
static rcl_publisher_t commands_pub;

static std_msgs__msg__Float32 distance_msg;
static std_msgs__msg__String command_msg;
static char command_buffer[64];

static bool ros_ready = false;
static float fake_distance_m = 0.5f;
static int direction = 1;
static uint32_t seq = 0;

#define RCCHECK(fn) { rcl_ret_t rc = fn; if (rc != RCL_RET_OK) { error_loop("RCL fatal", rc); } }
#define RCSOFTCHECK(fn) { (void)(fn); }

static void error_loop(const char *label, rcl_ret_t rc)
{
    Serial.printf("[micro-ROS] %s (rc=%d)\n", label, (int)rc);
    while (1) {
        delay(1000);
    }
}

static void connect_wifi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
    uint32_t start_ms = millis();
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
        if (millis() - start_ms > 30000) {
            Serial.printf("\n[WiFi] Connection timeout (status=%d)\n", (int)WiFi.status());
            start_ms = millis();
        }
    }

    Serial.printf("\n[WiFi] Connected. IP=%s Gateway=%s\n",
                  WiFi.localIP().toString().c_str(),
                  WiFi.gatewayIP().toString().c_str());
}

static void timer_callback(rcl_timer_t *timer_ptr, int64_t last_call_time)
{
    (void)last_call_time;
    if (timer_ptr == NULL) {
        return;
    }

    fake_distance_m += (0.02f * direction);
    if (fake_distance_m > 0.95f) {
        fake_distance_m = 0.95f;
        direction = -1;
    } else if (fake_distance_m < 0.10f) {
        fake_distance_m = 0.10f;
        direction = 1;
    }

    distance_msg.data = fake_distance_m;
    snprintf(command_buffer, sizeof(command_buffer), "FAKE_CMD_%lu", (unsigned long)seq++);
    command_msg.data.size = strlen(command_buffer);

    RCSOFTCHECK(rcl_publish(&distances_pub, &distance_msg, NULL));
    RCSOFTCHECK(rcl_publish(&commands_pub, &command_msg, NULL));

    Serial.printf("[PUB] uwb_distances=%.3f, uwb_commands=%s\n", distance_msg.data, command_buffer);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[BOOT] ESP32 micro-ROS fake UWB publisher");

    connect_wifi();

    IPAddress agent_ip = WiFi.gatewayIP();
    Serial.printf("[micro-ROS] Using agent IP %s:%d\n", agent_ip.toString().c_str(), AGENT_PORT);

    set_microros_wifi_transports(
        (char *)WIFI_SSID,
        (char *)WIFI_PASSWORD,
        agent_ip,
        AGENT_PORT);

    delay(2000);

    allocator = rcl_get_default_allocator();

    RCCHECK(rclc_support_init(&support, 0, NULL, &allocator));
    RCCHECK(rclc_node_init_default(&node, "esp32_uwb_node", "", &support));

    RCCHECK(rclc_publisher_init_default(
        &distances_pub,
        &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
        "uwb_distances"));

    RCCHECK(rclc_publisher_init_default(
        &commands_pub,
        &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
        "uwb_commands"));

    command_msg.data.data = command_buffer;
    command_msg.data.capacity = sizeof(command_buffer);
    command_msg.data.size = 0;

    RCCHECK(rclc_timer_init_default(
        &timer,
        &support,
        RCL_MS_TO_NS(PUBLISH_PERIOD_MS),
        timer_callback));

    RCCHECK(rclc_executor_init(&executor, &support.context, 1, &allocator));
    RCCHECK(rclc_executor_add_timer(&executor, &timer));

    ros_ready = true;
    Serial.println("[micro-ROS] Ready and publishing fake data");
}

void loop()
{
    if (ros_ready) {
        RCSOFTCHECK(rclc_executor_spin_some(&executor, RCL_MS_TO_NS(50)));
    }
    delay(10);
}
