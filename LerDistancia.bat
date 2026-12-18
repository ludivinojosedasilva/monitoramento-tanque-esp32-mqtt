@echo off
cd /d "C:\Program Files\Mosquitto"
mosquitto_pub -d -h broker.emqx.io -t "grupo24250045_comandos" -m "leia distancia"
pause