from pathlib import Path
import subprocess
import cv2
import numpy as np

project = Path('week14-srs')
output = project / 'build/demo.mp4'
font = cv2.FONT_HERSHEY_SIMPLEX
with subprocess.Popen(
    ['wsl.exe', '-d', 'Ubuntu', '--', './week14-srs/build/week14_srs', '--video'],
    stdout=subprocess.PIPE,
) as process:
    width, height, fps, frame_count = map(int, process.stdout.readline().split())
    writer = cv2.VideoWriter(str(output), cv2.VideoWriter_fourcc(*'mp4v'), fps, (width, height))
    if not writer.isOpened():
        raise RuntimeError('Could not open the MP4 encoder')
    try:
        for i in range(frame_count):
            frame = process.stdout.read(width * height * 3)
            if len(frame) != width * height * 3:
                raise RuntimeError(f'Incomplete OpenGL frame {i}')
            display = cv2.cvtColor(np.frombuffer(frame, np.uint8).reshape(height, width, 3),
                                  cv2.COLOR_RGB2BGR)
            sec = i / fps
            mode = 'POINT LIGHT' if sec < 24 else 'SPOTLIGHT  /  P'
            cv2.putText(display, 'Materials Stand', (30, 48), font, 1.03, (242, 244, 249), 2, cv2.LINE_AA)
            cv2.putText(display, mode, (31, 78), font, 0.57, (249, 194, 115), 1, cv2.LINE_AA)
            cv2.putText(display, 'A-E: material presets   |   1-5: distance and attenuation',
                        (30, height - 41), font, 0.47, (215, 221, 231), 1, cv2.LINE_AA)
            cv2.line(display, (30, height - 21), (width - 30, height - 21), (59, 65, 77), 2)
            cv2.line(display, (30, height - 21), (30 + round((width - 60) * i / (frame_count - 1)),
                     height - 21), (249, 194, 115), 2)
            writer.write(display)
    finally:
        writer.release()
    if process.wait() != 0:
        raise RuntimeError('OpenGL renderer did not finish the recording')
cap = cv2.VideoCapture(str(output))
count = round(cap.get(cv2.CAP_PROP_FRAME_COUNT))
duration = count / cap.get(cv2.CAP_PROP_FPS)
assert count == frame_count and duration == 36.0
for second in (0, 5, 17, 23, 25, 35):
    cap.set(cv2.CAP_PROP_POS_MSEC, 1000 * second)
    ok, frame = cap.read()
    assert ok and frame.shape[:2] == (height, width)
    cv2.imwrite(str(project / f'build/video-{second}.png'), frame)
cap.release()
output.replace(project / 'demo.mp4')
print(f'Video verified: {count} frames, {duration:.1f} seconds, {width}x{height}.')
