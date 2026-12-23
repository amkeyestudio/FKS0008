# ==================== Import Modules ====================
# Toolbox that drives the car hardware
from ESP32S3_4WD_Car import Keyes_ESP32S3_4WD
# time module for delays and the loop period
import time

# Create the car object; every command below goes through it
car = Keyes_ESP32S3_4WD()

# ==================== Line Tracking Sensor ====================
# The 5-channel module hangs on the PCF8574 expander, which talks over I2C
I2C_SCL = 9   # I2C clock line
I2C_SDA = 8   # I2C data line
car.Line_init(I2C_SCL, I2C_SDA)

# ==================== Motor Pins ====================
MOTOR_AIN = 40  # Left wheel direction
MOTOR_AEN = 41  # Left wheel speed
MOTOR_BIN = 38  # Right wheel direction
MOTOR_BEN = 21  # Right wheel speed
car.Motor_init(MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN)

# ==================== Speed Parameters ====================
BASE_SPEED = 190         # Straight-line speed
SPIN_SPEED = 210         # Differential speed for the sharpest turns
START_DELAY_MS = 2000    # Pause before the first move, so the car can be placed on the tape
DEBUG_INTERVAL_MS = 500  # Print ABCDE at most twice a second; set to 0 to silence

# Remember the last deviation: 0 straight, 1 line on the left, 2 line on the right
last_dir = 0

# Stop first, then wait, so the car does not jump off the table on power-up
car.stop_motor()
print("Line Tracking Start")
time.sleep_ms(START_DELAY_MS)

last_print = time.ticks_ms()

# ==================== Main Loop ====================
while True:
    # 1 means the probe sees the black line, 0 means white
    A, B, C, D, E = car.Line_get_data()

    # Pack the five probes into one 5-bit state code
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    # Three levels of correction: the further the line has drifted, the harder the turn
    if state in (0b00100, 0b01110, 0b11111):
        # Centred, wide line, or crossing: go straight
        car.drive_motors(BASE_SPEED, BASE_SPEED)
        last_dir = 0
    elif state == 0b01100:
        # Slightly left: only the inner wheel slows down
        car.drive_motors(BASE_SPEED // 2, BASE_SPEED)
        last_dir = 1
    elif state in (0b01000, 0b11100):
        # Left: pivot around the stopped left wheel
        car.drive_motors(0, BASE_SPEED)
        last_dir = 1
    elif state in (0b11000, 0b10000):
        # Far left: spin in place, left wheel reversed
        car.drive_motors(-SPIN_SPEED, SPIN_SPEED)
        last_dir = 1
    elif state == 0b00110:
        # Slightly right: only the inner wheel slows down
        car.drive_motors(BASE_SPEED, BASE_SPEED // 2)
        last_dir = 2
    elif state in (0b00010, 0b00111):
        # Right: pivot around the stopped right wheel
        car.drive_motors(BASE_SPEED, 0)
        last_dir = 2
    elif state in (0b00011, 0b00001):
        # Far right: spin in place, right wheel reversed
        car.drive_motors(SPIN_SPEED, -SPIN_SPEED)
        last_dir = 2
    elif state == 0b00000:
        # Line lost: search towards the side it was last seen on
        if last_dir == 1:
            car.drive_motors(-SPIN_SPEED, SPIN_SPEED)
        elif last_dir == 2:
            car.drive_motors(SPIN_SPEED, -SPIN_SPEED)
        else:
            car.stop_motor()
    # Any other combination is a crossing or noise: hold the previous command

    # Throttled status print, cheap enough to leave in the control loop
    if DEBUG_INTERVAL_MS and time.ticks_diff(time.ticks_ms(), last_print) >= DEBUG_INTERVAL_MS:
        print("ABCDE={}{}{}{}{}  state={}".format(A, B, C, D, E, bin(state)))
        last_print = time.ticks_ms()

    # Control period
    time.sleep_ms(2)
