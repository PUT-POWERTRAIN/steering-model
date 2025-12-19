import time
import serial
import crcmod

crc16 = crcmod.mkCrcFun(0x11021, initCrc=0x0000, rev=False, xorOut=0x0000)

serial_port = serial.Serial(
    port="/dev/ttyACM1",
    baudrate=9600,
    bytesize=serial.EIGHTBITS,
    parity=serial.PARITY_NONE,
    stopbits=serial.STOPBITS_ONE,
)

time.sleep(1)

try:
    while True:
        data = serial_port.read(5)
        packet_crc = ((data[3] << 8) | data[4])
        calculated_crc = crc16(data[0:3])
        # print(f'{hex(data[0])}, {hex(data[1])}, {hex(data[3])}')
        id = data[0]
        if calculated_crc != packet_crc:
            print(f"CRC dont match dropping packet with id: {id}")
        else:
            value = ((data[1] << 8) | data[2]) / 0xFFFF
            if id == 1: #throttle packet
                print(f"throttle: {value}")
            elif id == 2: #deflection packet
                print(f"deflection: {(value * 2) - 1}")
        # print(f'id: {data[0]}, throttle value: {((data[1] << 8) | data[2]) / 0xFFFF}, calculated_crc: {hex(calculated_crc)}, packet crc: {hex(packet_crc)}')
except KeyboardInterrupt:
    print("ctrl c detected")
finally:
    serial_port.close()
