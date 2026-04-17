from launch import LaunchDescription     #导入用于描述要启动哪些节点的
from launch_ros.actions import Node      #从库中导入NODE，用于专门定义，启动一个ros2节点
import os                                #导入操作系统系统相关工具库，后面用来拼接文件路径，找yaml
from ament_index_python.packages import get_package_share_directory   #导入ros2功能包路径查找工具

def generate_launch_description():
	pkg_path=get_package_share_directory('turtle_project')
	config_path=os.path.join(pkg_path,'config','turtle_config.yaml')
	
	#返回一个对象，里面是launch一键启动的节点
	return LaunchDescription([
	#启动小海龟
	Node(
	    package='turtlesim',
            executable='turtlesim_node',
            name='turtlesim'
        ),
        
        # 自动运动控制节点（避障+正弦/方波模式）
        Node(
            package='turtle_project',
            executable='turtle_controller',
            name='turtle_controller',
            parameters=[config_path],
            output='screen'
        ),

        # 自制遥控器节点
        Node(
            package='turtle_project',
            executable='turtle_remote',
            name='turtle_remote',
            output='screen'
        ),
    ])
