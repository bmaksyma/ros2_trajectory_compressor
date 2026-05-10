# Trajectory Manager

A ROS 2 package for compressing and managing UAV trajectories. It supports subscribing to local predicted trajectories, compressing them for lower bandwidth communication, and automatically discovering and decompressing trajectories from other drones in a multi-UAV setup.

## Features

- **Trajectory Compression:** Subscribes to the local UAV's `predicted_trajectory` (from MPC tracker), compresses the trajectory points by a configured scaling factor, and publishes the result to `compressed_trajectory`.
- **Peer Discovery & Decompression:** Automatically discovers other UAVs' `compressed_trajectory` topics, subscribes to them, applies decompression, and republishes the trajectories for the local `mpc_tracker` to perform collision avoidance.
- **Simulation Node:** Includes a `TrajectorySimulator` to generate testing/dummy trajectories for multiple UAVs.

## Nodes

### 1. `trajectory_modifier` (`TrajectoryManager`)
The main node responsible for trajectory compression and decompression.

* **Subscribes to:**
  * `/{UAV_NAME}/control_manager/mpc_tracker/predicted_trajectory` (Local uncompressed trajectory)
  * `/{OTHER_UAV}/trajectory_modifier/compressed_trajectory` (Automatically discovered remote trajectories)
* **Publishes to:**
  * `/{UAV_NAME}/trajectory_modifier/compressed_trajectory` (Local compressed trajectory)
  * `/{OTHER_UAV}/...` (Decompressed trajectories for the local MPC tracker)

### 2. `trajectory_simulator` (`TrajectorySimulator`)
A node used to simulate trajectories of different UAVs. Helpful for testing compression & decompression without a full MRS stack or physics simulator.

## Dependencies
- ROS 2 (rclcpp)
- `mrs_msgs` (Needs the `FutureTrajectory` and `FuturePoint` message definitions)

## Usage

You can build the workspace using `colcon`:

```bash
cd ros2_ws
colcon build --packages-select trajectory_manager
source install/setup.bash
```

Run the trajectory modifier node:
```bash
ros2 run trajectory_manager trajectory_modifier
```

Run the simulator node (for testing without an external MPC tracker):
```bash
ros2 run trajectory_manager trajectory_simulator
```

## Configuration
- The node uses the `UAV_NAME` environment variable to determine the local drone namespace. If not set, it will attempt to deduce it from existing topic names or fallback to `uav255`.
- **Compression Scale:** Currently defined as a macro `COMPRESSION_SCALE 4` in the source code. It reduces the size of the trajectory by picking every 4th point.
