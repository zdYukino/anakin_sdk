#pragma once

#include <anakin_sdk/msg/robot_state_frame.hpp>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>

namespace anakin {

inline constexpr const char* torso_imu_frame = "imu_in_torso";
inline constexpr const char* torso_imu_parent_frame = "torso_link";
inline constexpr const char* torso_imu_topic = "rt/secondary_imu";
// Fixed simulation/training mount; its axes are identical to torso_link.
inline constexpr std::array<double, 3> torso_imu_position_m{-.03959, -.00224, .14792};
inline constexpr std::array<double, 4> torso_imu_mount_quaternion_xyzw{0., 0., 0., 1.};

inline bool valid_torso_measurement(const sensor_msgs::msg::Imu& imu) {
  const auto& q = imu.orientation;
  const auto norm = q.w*q.w + q.x*q.x + q.y*q.y + q.z*q.z;
  if (!std::isfinite(norm) || std::abs(norm - 1.) > .001) return false;
  for (const auto* vector : {&imu.angular_velocity, &imu.linear_acceleration})
    if (!std::isfinite(vector->x) || !std::isfinite(vector->y) || !std::isfinite(vector->z)) return false;
  return true;
}

enum class TorsoImuStatus { Available, Missing, InvalidMeasurement, InvalidTiming, TooOld, Skewed };

inline const char* torso_imu_detail(TorsoImuStatus status) {
  switch (status) {
    case TorsoImuStatus::Available: return "Direct torso IMU available";
    case TorsoImuStatus::Missing: return "Direct torso IMU missing";
    case TorsoImuStatus::InvalidMeasurement: return "Direct torso IMU frame or measurement invalid";
    case TorsoImuStatus::InvalidTiming: return "Direct torso IMU receive timing invalid";
    case TorsoImuStatus::TooOld: return "Direct torso IMU receive age exceeded";
    case TorsoImuStatus::Skewed: return "Torso/joint receive-time skew exceeded";
  }
  return "Unknown torso IMU status";
}

// No wall-clock comparison or invented hardware synchronization. held is the
// consumer's monotonic elapsed time since receiving this assembled state.
inline TorsoImuStatus torso_imu_status(const anakin_sdk::msg::RobotStateFrame& frame,
    std::chrono::nanoseconds held = std::chrono::nanoseconds::zero()) {
  using Frame = anakin_sdk::msg::RobotStateFrame;
  if (!(frame.validity & Frame::VALID_TORSO_IMU) || frame.torso_imu_receive_seq == 0)
    return TorsoImuStatus::Missing;
  if (frame.torso_imu.header.frame_id != torso_imu_frame || !valid_torso_measurement(frame.torso_imu))
    return TorsoImuStatus::InvalidMeasurement;
  if (held.count() < 0 || frame.torso_imu_max_age_ns == 0 || frame.torso_joint_max_skew_ns == 0)
    return TorsoImuStatus::InvalidTiming;
  if (frame.torso_joint_receive_skew_ns > frame.torso_joint_max_skew_ns)
    return TorsoImuStatus::Skewed;
  if (frame.torso_imu_age_ns > frame.torso_imu_max_age_ns ||
      static_cast<uint64_t>(held.count()) > frame.torso_imu_max_age_ns - frame.torso_imu_age_ns)
    return TorsoImuStatus::TooOld;
  return TorsoImuStatus::Available;
}

}  // namespace anakin
