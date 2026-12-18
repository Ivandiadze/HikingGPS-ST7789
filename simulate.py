"""Dry run by default. To transmit use python simulate.py COM7 with pyserial."""
import sys
import time
from functools import reduce
from operator import xor

def frame(body):
    checksum = reduce(xor, body.encode("ascii"))
    return f"${body}*{checksum:02X}\r\n".encode("ascii")

def stream():
    # 10 seconds at rest, 100 m north, 30 seconds to switch mode,
    # return with a simulated outage, then remain at the start.
    positions = [0]*10 + list(range(1,101)) + [100]*30 + list(range(99,-1,-1)) + [0]*10
    last = 0
    for i, metres in enumerate(positions):
        valid = not 175 <= i < 181
        utc = f"12{i//60:02}{i%60:02}.00"
        lat = f"52{metres*60/111200:08.5f}"
        coord = f"{lat},N,01300.00000,E"
        speed = "1.94" if last != metres else "0.00"
        direction = 180 if last > metres else 0
        last = metres
        yield (frame("GPGSA,A,3,01,02,03,04,05,06,07,08,,,,,1.3,1.0,1.0" if valid else "GPGSA,A,1,,,,,,,,,,,,,,,")
               + frame("GPGSV,2,1,08,01,44,102,34,02,56,120,46,03,10,091,16,04,71,201,39")
               + frame("GPGSV,2,2,08,05,42,102,48,06,50,109,29,07,12,082,43,08,70,202,25")
               + frame(f"GPGGA,{utc},{coord},{int(valid)},{8 if valid else 0:02},1.0,45.0,M,40.0,M,,")
               + frame(f"GPRMC,{utc},{'A' if valid else 'V'},{coord},{speed},{direction},151226,,,A"))

if __name__ == "__main__":
    packets = list(stream())
    assert len(packets) == 250
    for packet in packets:
        for line in packet.splitlines():
            body, crc = line[1:].split(b"*")
            assert line.startswith(b"$") and len(line)<81 and reduce(xor,body)==int(crc,16)
    assert sum(b",V," in p for p in packets)==6
    print("1250 NMEA sentences verified, 6 invalid fixes")
    if len(sys.argv)>1:
        import serial
        with serial.Serial(sys.argv[1],9600) as uart:
            start = time.monotonic()
            for i, packet in enumerate(packets):
                time.sleep(max(0,start+i-time.monotonic()))
                uart.write(packet)
                if i==110:
                    print("Hold MODE for 800 ms now",flush=True)


