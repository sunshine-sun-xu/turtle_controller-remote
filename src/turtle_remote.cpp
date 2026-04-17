#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "std_srvs/srv/set_bool.hpp"
#include <termios.h>
#include <unistd.h>


//函数作用:按以下键盘就立刻响应，不需要再按一下回车键
int getch()
{
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    
    int ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}

class TurtleRemote : public rclcpp::Node
{
public:
    TurtleRemote() : Node("turtle_remote")
    {
        vel_pub_ = create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
        client_ = create_client<std_srvs::srv::SetBool>("/change_mode");
        RCLCPP_INFO(get_logger(), "遥控：WASD移动  1=正弦  2=方波");
    }

    void run()
    {
        while (rclcpp::ok())
        {
        	//创建速度消息
            auto vel = geometry_msgs::msg::Twist();
            int c = getch();

	//实现wasd键盘控制移动，像4399小游戏一样，所以前面需要搞一个立即响应
            if (c == 'w') vel.linear.x = 1.5;
            if (c == 's') vel.linear.x = -1.0;
            if (c == 'a') vel.angular.z = 1.2;
            if (c == 'd') vel.angular.z = -1.2;

	//模式切换
            if (c == '1') set_mode(false);
            if (c == '2') set_mode(true);

	//发布速度消息
            vel_pub_->publish(vel);
        }
    }

private:
    void set_mode(bool mode)
    {
        auto req = std::make_shared<std_srvs::srv::SetBool::Request>();
        req->data = mode;
        client_->async_send_request(req);
    }

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub_;
    rclcpp::Client<std_srvs::srv::SetBool>::SharedPtr client_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleRemote>();
    node->run();
    rclcpp::shutdown();
    return 0;
}

