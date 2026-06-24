import time

print('Starting RPM/Speed simulation...')
for speed in range(0, 51, 10):  # Only up to 50
    rpm = int(speed * 30)
    msg = f'{rpm},{speed}'
    print(f'Would send: {msg}')
print('Ramp down...')
for speed in range(50, -1, -10):
    rpm = int(speed * 30)
    msg = f'{rpm},{speed}'
    print(f'Would send: {msg}')
print('Simulation complete.')