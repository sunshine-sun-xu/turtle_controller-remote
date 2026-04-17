#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"		//导入速度消息类型
// 只改这一行：Pose.hpp → pose.hpp （全小写，ROS2 Humble 要求）
#include "turtlesim/msg/pose.hpp"		    //导入小海龟位置消息类型
#include "std_srvs/srv/set_bool.hpp"		//导入服务类型，用来按1/2的和时候能切换
#include <cmath>				//数学库，主要是正弦式前进要用

using namespace std::chrono_literals;

class TurtleController : public rclcpp::Node
{
public:
	//模式一：正弦式
    TurtleController() : Node("turtle_controller"), mode_(1)
    {
    	//声明参数
        declare_parameter<double>("linear_speed", 1.2);
        declare_parameter<double>("angular_speed", 1.0);
        declare_parameter<double>("obstacle_threshold", 1.5);


	/*
	
	小海龟官方已经把位置的发布和速度的订阅做了
	*/
	
	//速度话题发布者
        vel_pub_ = create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
        //位置话题订阅+自动回调
        pose_sub_ = create_subscription<turtlesim::msg::Pose>(
            "/turtle1/pose", 10,
            std::bind(&TurtleController::pose_callback, this, std::placeholders::_1));
	//定时器，每50ms执行update函数，重新获取一次运动参数
        timer_ = create_wall_timer(50ms, std::bind(&TurtleController::update, this));
	
	//创建服务
        // 👇 这里修复了！！！ srv/SetBool → srv::SetBool
        srv_ = create_service<std_srvs::srv::SetBool>(
            "/change_mode",
            std::bind(&TurtleController::set_mode, this,
                std::placeholders::_1, std::placeholders::_2));

        RCLCPP_INFO(get_logger(), "自动控制器启动：1=正弦 2=方波");
    }

private:
    void pose_callback(const turtlesim::msg::Pose::SharedPtr msg)
    {
        current_pose_ = *msg;
    }

    bool set_mode(std_srvs::srv::SetBool::Request::SharedPtr req,
                  std_srvs::srv::SetBool::Response::SharedPtr res)
    {
        mode_ = req->data ? 2 : 1;
        res->success = true;
        res->message = (mode_ == 1) ? "正弦模式" : "方波模式";
        //打印日志需要C的字符串，而res->message是C++的，用c_str()转过来
        RCLCPP_INFO(get_logger(), res->message.c_str());
        return true;
    }

    void update()
    {
        get_parameter("linear_speed", linear_);
        get_parameter("angular_speed", angular_);
        get_parameter("obstacle_threshold", obs_dist_);

        geometry_msgs::msg::Twist vel;

        // 边界避障
        //如果靠近边界
        if (current_pose_.x < obs_dist_ || current_pose_.x > 11.0-obs_dist_ ||
            current_pose_.y < obs_dist_ || current_pose_.y > 11.0-obs_dist_)
        {
        	//后退
            vel.linear.x = -linear_ * 0.4;
            
            //快速转向
            vel.angular.z = angular_ * 1.0;
        }
        else
        {
            vel.linear.x = linear_;
            //当前时间，用于完成周期性转向
            double t = now().seconds();
            if (mode_ == 1)
                vel.angular.z = angular_ * sin(t);
            else
                vel.angular.z = angular_ * (sin(t) > 0 ? 1.0 : -1.0);
        }

        vel_pub_->publish(vel);
    }

	//成员变量
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr pose_sub_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr srv_;

    turtlesim::msg::Pose current_pose_;
    int mode_;
    //速度，避障参数
    double linear_, angular_, obs_dist_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<TurtleController>());
    rclcpp::shutdown();
    return 0;
}

