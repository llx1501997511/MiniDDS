import argparse
import time
import sys
import rclpy
from rclpy.executors import ExternalShutdownException
from std_msgs.msg import String


def main():

    parser = argparse.ArgumentParser(description="Check MiniDDS demo messages in ROS 2")
    parser.add_argument("--rounds", type=int, default=2, choices=(1, 2))
    parser.add_argument("--topic", default="/minidds/imu")
    args = parser.parse_args()
    expected = [f"imu\t{i}\thello-{i}" for i in range(5)]
    received = []


    rclpy.init(args=[])
    node = rclpy.create_node("verify_minidds_bridge")
    sub = node.create_subscription(String, args.topic,
                                   lambda msg: received.append(msg.data), 10)
    try:
        for index in range(1, args.rounds + 1):
            received.clear()
            deadline = time.monotonic() + 15.0
            while node.count_publishers(args.topic) < 1 and time.monotonic() < deadline:
                rclpy.spin_once(node, timeout_sec=0.1)
            if node.count_publishers(args.topic) != 1:
                print("FAIL: expected one bridge publisher on", args.topic, file=sys.stderr)
                return 1
            discovery_end = time.monotonic() + 1.0
            while time.monotonic() < discovery_end:
                rclpy.spin_once(node, timeout_sec=0.1)
            if received:
                print("FAIL: messages arrived before READY:", repr(received), file=sys.stderr)
                return 1
            print(f"ROUND {index} READY: publish exactly 5 once", flush=True)
            deadline = time.monotonic() + 25.0
            while len(received) < len(expected) and time.monotonic() < deadline:
                rclpy.spin_once(node, timeout_sec=0.1)
            quiet_end = time.monotonic() + 0.75
            while time.monotonic() < quiet_end:
                rclpy.spin_once(node, timeout_sec=0.1)
            if received != expected:
                print("FAIL: expected", repr(expected), file=sys.stderr)
                print("      received", repr(received), file=sys.stderr)
                return 1
            print(f"ROUND {index} PASS: 5/5, seq 0..4, exact text", flush=True)
        return 0
    except (KeyboardInterrupt, ExternalShutdownException):
        return 130
    finally:
        node.destroy_subscription(sub)
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    raise SystemExit(main())