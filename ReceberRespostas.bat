@echo off
title Respostas do Tanque
cd /d "C:\Program Files\Mosquitto"
mosquitto_sub -d -h broker.emqx.io -t "grupo24250045_tanque" -v
pause