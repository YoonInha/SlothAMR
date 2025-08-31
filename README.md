# ROS2 기반 주행 로봇 프로젝트

## 개요
* Computer visioning을 이용한 주행 로봇

## 목적
* 시리얼 통신 연결 및 제어
* 카메라 및 센서 정보 분석 및 인풋 처리
* ROS를 이용한 기계부 제어

## 개발 환경
* Firmware : Atmega128
* python 3.12
* Microchip Studio 7.0.2594


## Target Platform
* Ubuntu 22.04.5 LTS (Raspberry pi4)

## 프로젝트 세팅

### 하드웨어
* 프로젝트 경로\Script\ 이하에 circuit 구성 업로드 예정

### 하드웨어 구성
* USB Camera
* stepper motor driver  2EA

| 이름 (종류)                | 수량               |
| ---------------------     | ---------------- |
| USB Camera                | 1 EA |
| stepper motor driver      | 2 EA |
| unipolar stepper motor    | 2 EA |
| Atmega128                 | 1 EA |
| Linear Voltage Regulator  | 3 EA |
| Raspberry pi 4            | 1 EA |

## 빌드 및 설치

## 사용 가이드

### 카메라
* 프로젝트 경로\Script\Controller\RND\에서 다음을 실행 
* 영상을 전송받을 PC의 로컬 네트워크 주소는 환경에 맞게 수정 필요 (추후 .env 처리)

```
python3 sendvideo.py
```

### 펌웨어 동작 디버깅
* 하드웨어 (모터 및 블루투스)기능 확인하기 위함
* 추후 ROS2와 연동하여 ROS2에서 제어
* hc-06 블루투스 직렬포트 모듈을 사용중이므로 Putty를 사용해 직렬통신 연결
* 키입력
    * w : 전진
    * s : 후진
    * a : 좌회전
    * d : 우회전



## 제작자 및 기여자
| 이름                    | 역할               |
| --------------------- | ---------------- |
| YoonInha              | 기획 및 전체 구현       |
| OpenAI ChatGPT        | 문서 정리 및 초기 설계 보조 |


## Release Note
[Release Note v0.x](documents/ReleaseNote_v0_x.md)

## License

This project is licensed under the [Apache License 2.0](LICENSE).  
© 2025 YoonInha
