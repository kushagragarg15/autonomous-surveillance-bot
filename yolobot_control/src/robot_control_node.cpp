#include <chrono>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "sensor_msgs/msg/joy.hpp"

using namespace std::chrono_literals;

// Global velocity message that both nodes will share
geometry_msgs::msg::Twist vel_msg;
std::mutex vel_msg_mutex;

class Commander : public rclcpp::Node
{
public:
    Commander() : Node("commander")
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/yolobot/cmd_vel", 10);
        timer_ = this->create_wall_timer(
            20ms, std::bind(&Commander::timer_callback, this));
        
        RCLCPP_INFO(this->get_logger(), "Commander node initialized");
    }

private:
    void timer_callback()
    {
        std::lock_guard<std::mutex> lock(vel_msg_mutex);
        publisher_->publish(vel_msg);
    }

    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
};

class JoySubscriber : public rclcpp::Node
{
public:
    JoySubscriber() : Node("joy_subscriber")
    {
        subscription_ = this->create_subscription<sensor_msgs::msg::Joy>(
            "joy", 10, std::bind(&JoySubscriber::listener_callback, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "Joy subscriber node initialized");
    }

private:
    void listener_callback(const sensor_msgs::msg::Joy::SharedPtr msg)
    {
        std::lock_guard<std::mutex> lock(vel_msg_mutex);
        
        // Check if axes exist before accessing
        if (msg->axes.size() >= 2) {
            vel_msg.linear.x = msg->axes[1];
            vel_msg.linear.y = 0.0;
            vel_msg.angular.z = msg->axes[0];
        }
    }

    rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr subscription_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);

    // Create both nodes
    auto commander = std::make_shared<Commander>();
    auto joy_subscriber = std::make_shared<JoySubscriber>();

    // Create a multi-threaded executor
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(commander);
    executor.add_node(joy_subscriber);

    // Spin in a separate thread
    std::thread executor_thread([&executor]() {
        executor.spin();
    });

    // Main loop with rate control
    rclcpp::Rate rate(2);
    while (rclcpp::ok()) {
        rate.sleep();
    }

    // Cleanup
    rclcpp::shutdown();
    executor_thread.join();

    return 0;
}
