from ultralytics import YOLO
from ultralytics.utils.plotting import Annotator 
model = YOLO('yolov8n.pt')

import socket
import json
import time
from random import randint


ip = '127.0.0.1'
port = 9999
socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

mouseX,mouseY = 0,0
def draw_circle(event,x,y,flags,param):
    if event == cv2.EVENT_LBUTTONDOWN:
        print(x, " ", y)

import cv2
import numpy as np
cv2.namedWindow('image', cv2.WND_PROP_FULLSCREEN)
cv2.setMouseCallback('image',draw_circle)

cap = cv2.VideoCapture('udpsrc port=5000 ! application/x-rtp,encoding-name=JPEG,payload=26'
    '! rtpjpegdepay ! jpegdec ! videoconvert ! appsink'
    , cv2.CAP_GSTREAMER)

ilowH = 165
ihighH = 179
ilowS = 165
ihighS = 232
ilowV = 108
ihighV = 255


opc_dict = {}
opc_dict["keeper_lat_pos"] = 220.0
opc_dict["def_lat_pos"] = 170.0
opc_dict["keeper_rot_pos"] = 100.0
opc_dict["def_rot_pos"] = 100.0
#opc_dict["def_lat_pos"] = 140
socket.sendto(json.dumps(opc_dict).encode("utf-8"), (ip, port))

keep_rot = 100
def_rot = 100
i = 0
while True:
    # Capture frame-by-frame
    ret, frame = cap.read()
    if not ret:
        print
        continue

    i = i + 1
    if i % 10 == 0:
        continue
    frame = np.array(frame[110:450, 0:560])
    frame = cv2.flip(frame, 0)

    #print("frame")
    hsv = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV)
    lower_hsv = np.array([ilowH, ilowS, ilowV])
    higher_hsv = np.array([ihighH, ihighS, ihighV])
    mask = cv2.inRange(hsv, lower_hsv, higher_hsv)

    #frame = cv2.bitwise_and(frame, frame, mask=mask)

    cnts = cv2.findContours(mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    cnts = cnts[0] if len(cnts) == 2 else cnts[1]
    
    ball_x = None
    ball_y = None
    if len(cnts) > 0:
        cnts = sorted(cnts, key=cv2.contourArea, reverse=False)
        #print(cnts[0]
        for c in cnts:
            if cv2.contourArea(c) > 20:
                ((x, y), radius) = cv2.minEnclosingCircle(c)
                cv2.circle(frame, (int(x), int(y)), int(radius),
                    (0, 255, 255), 2)
                cv2.circle(frame, (int(x), int(y)), 5, (0, 0, 255), -1)
                #print("pos", x, " ",y)
                ball_x = x
                ball_y = y

    if ball_x is not None:
        if ball_y > 126 and ball_y < 232:
            opc_dict["keeper_lat_pos"] = ball_y
            opc_dict["def_lat_pos"] = ball_y + randint(-20, 20)
            opc_dict["def_lat_pos"] = np.clip(opc_dict["def_lat_pos"], 40, 310)

            opc_dict["keeper_rot_pos"] = 100 + randint(-10, 10)
            #opc_dict["keeper_rot_pos"] = np.clip(opc_dict["def_rot_pos"], 0, 200)

            opc_dict["def_rot_pos"] = 100 + randint(-10, 10)
            #opc_dict["def_rot_pos"] = np.clip(opc_dict["def_rot_pos"], 0, 200)

        print(opc_dict)
        socket.sendto(json.dumps(opc_dict).encode("utf-8"), (ip, port))


        
    #if ball < 540

    

    #Tor Positionen y = 134 und 232
    

    #Def Stange x 540

    #print(opc_dict)

    cv2.namedWindow('image')
    #cv2.setWindowProperty("image", cv2.WND_PROP_FULLSCREEN, cv2.WINDOW_FULLSCREEN)
    #frame = cv2.resize(frame, (3840, 2160))
    cv2.imshow('image', frame)

    k = cv2.waitKey(20) & 0xFF
    if k == 27:
        break
    elif k == ord('a'):
        print(mouseX, " ", mouseY)
    if cv2.waitKey(1) & 0xFF == ord('q'):   
        break

cap.release()
cv2.destroyAllWindows()