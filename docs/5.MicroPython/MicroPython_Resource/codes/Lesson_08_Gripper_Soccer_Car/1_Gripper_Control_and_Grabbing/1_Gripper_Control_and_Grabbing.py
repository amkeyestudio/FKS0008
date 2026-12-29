# Import the car control class for the ESP32S3 4WD car
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# Import the time module for delays
import time

STEP_MS = 15               # Delay per degree (ms), smaller is faster
CLAW_OPEN = 110            # Gripper fully open
CLAW_CLOSE = 60            # Gripper closed

# Create the car object
car = Keyes_ESP32S3_4WD()

# Keep the motors still and the pan servo centered: a floating motor input makes
# the wheels creep, and a floating pan signal picks up noise from the gripper PWM
car.Motor_init(40, 41, 38, 21)
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

# Initialise the gripper servo on GPIO11 and start closed
car.Claw_Servo_init(11)
car.Claw_Servo_set_angle(CLAW_CLOSE)
time.sleep(1)

# Repeatedly open and close the gripper, one degree at a time
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):       # 60 -> 110: open
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1):   # 110 -> 60: close
        car.Claw_Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
