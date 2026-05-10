#include <chrono>
#include <memory>
#include <vector>
#include <functional>

#include <rclcpp/rclcpp.hpp>
#include <mrs_msgs/msg/future_trajectory.hpp>
#include <mrs_msgs/msg/future_point.hpp>

#define NUM_POINTS 40

using namespace std::chrono_literals;

using TrajectoryGenerator = std::function<void(std::vector<mrs_msgs::msg::FuturePoint>&)>;

class TrajectorySimulator : public rclcpp::Node {
public:
    TrajectorySimulator(const std::string& node_name, const std::string& topic_name, const std::string& uav_name, TrajectoryGenerator generator) 
        : Node(node_name), topic_name_(topic_name), uav_name_(uav_name), trajectory_generator_(generator) {
        publisher_ = this->create_publisher<mrs_msgs::msg::FutureTrajectory>(topic_name_, 10);
        timer_ = this->create_wall_timer(1000ms, [this](){ this->timer_callback(); });
        RCLCPP_INFO(this->get_logger(), "trajectory_simulator created for %s on topic %s", uav_name_.c_str(), topic_name_.c_str());
    }

    void set_trajectory_generator(TrajectoryGenerator generator) {
        trajectory_generator_ = generator;
    }

private:
    void timer_callback() {
        auto msg = mrs_msgs::msg::FutureTrajectory();
        
        msg.uav_name = uav_name_;
        msg.priority = 1;
        msg.collision_avoidance = true;

        trajectory_generator_(msg.points);

        RCLCPP_INFO(this->get_logger(), "publishing trajectory of %zu points", msg.points.size());
        publisher_->publish(msg);
    }

    std::string topic_name_;
    std::string uav_name_;
    TrajectoryGenerator trajectory_generator_;
    rclcpp::Publisher<mrs_msgs::msg::FutureTrajectory>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[]) {
    RCLCPP_INFO(rclcpp::get_logger("trajectory_simulator"), "Starting trajectory simulator...");
    rclcpp::init(argc, argv);
    auto executor = std::make_shared<rclcpp::executors::MultiThreadedExecutor>();

    auto custom_generator_1 = [](std::vector<mrs_msgs::msg::FuturePoint>& points) {
        for (int i = 0; i < 40; i++) {
            auto point = mrs_msgs::msg::FuturePoint();
            point.x = i * 0.5;
            point.y = std::sin(i * 0.1) * 5.0;
            point.z = 1.0 + i * 0.05;
            points.push_back(point);
        }
    };
    auto sim0 = std::make_shared<TrajectorySimulator>(
        "trajectory_simulator_0",
        "/uav0/control_manager/mpc_tracker/predicted_trajectory",
        "uav0",
        custom_generator_1
    );
    executor->add_node(sim0);

    auto custom_generator_2 = [](std::vector<mrs_msgs::msg::FuturePoint>& points) {
        for (int i = 0; i < 4; i++) { // here the number of points can be changed (now 4)
            auto point = mrs_msgs::msg::FuturePoint();
            point.x = i * 0.5;
            point.y = std::sin(i * 0.1) * 5.0;
            point.z = 1.0 + i * 0.05;
            points.push_back(point);
        }
    };
    auto sim1 = std::make_shared<TrajectorySimulator>(
        "trajectory_simulator_1",
        "/uav1/trajectory_modifier/compressed_trajectory",
        "uav1",
        custom_generator_2
    );
    executor->add_node(sim1);
    
    
    executor->spin();
    rclcpp::shutdown();
    return 0;
}