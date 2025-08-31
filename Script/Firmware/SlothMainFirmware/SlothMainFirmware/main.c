#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdbool.h>

#define SERVO_COUNT 6
#define SERVO_MIN_PULSE 1000
#define SERVO_MAX_PULSE 2000
#define SERVO_STEP 1
#define SERVO_UPDATE_INTERVAL 100  // 100 x 10us = 1ms

// 서보 관련
volatile uint16_t servoPulseWidths[SERVO_COUNT] = {1000, 1200, 1400, 1600, 1800, 2000};
volatile uint8_t servoDirections[SERVO_COUNT] = {1, 1, 1, 0, 0, 0};
volatile uint16_t currentPulseWidth = 0;
volatile uint8_t currentServo = 0;

// 스텝모터 관련
const uint8_t step_sequence[8] = {
	0b0001, 0b0011, 0b0010, 0b0110,
	0b0100, 0b1100, 0b1000, 0b1001
};
volatile uint8_t left_step_idx = 0;
volatile uint8_t right_step_idx = 0;
volatile uint8_t left_dir = 255;   // 0 = 정방향, 1 = 역방향, 255 = 정지
volatile uint8_t right_dir = 255;
volatile uint16_t step_timer = 0;
volatile uint16_t step_count = 0;

uint16_t servoUpdateCounter = 0;

// ================= UART0 관련 ==================
void uart0_init(unsigned int baud) {
	unsigned int ubrr = F_CPU / 16 / baud - 1;
	UBRR0H = (unsigned char)(ubrr >> 8);
	UBRR0L = (unsigned char)ubrr;
	UCSR0B = (1 << RXEN0) | (1 << TXEN0);
	UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void uart0_send(char data) {
	while (!(UCSR0A & (1 << UDRE0)));
	UDR0 = data;
}

void uart0_send_string(const char* str) {
	while (*str) {
		uart0_send(*str++);
	}
}

char uart0_receive(void) {
	while (!(UCSR0A & (1 << RXC0)));
	return UDR0;
}

// ================= IO 초기화 ===================
void initIO() {
	DDRF = 0xFF; // 서보 핀
	DDRA = 0xFF; // 스텝모터 핀
	PORTF = 0x00;
	PORTA = 0x00;
}

// ================= 타이머1 초기화 ==================
void initTimer1() {
	TCCR1A = 0x00;
	TCCR1B = (1 << WGM12) | (1 << CS10); // CTC 모드, 분주 없음
	OCR1A = 159; // 10us 간격
	TIMSK |= (1 << OCIE1A); // 비교 일치 인터럽트 허용
}

// ================= 스텝모터 회전 ===================
void rotate_stepper(uint8_t *step_idx, uint8_t direction) {
	if (direction == 0)
	*step_idx = (*step_idx + 1) % 8;
	else
	*step_idx = (*step_idx == 0) ? 7 : (*step_idx - 1);
}

// ================= 인터럽트 ======================
ISR(TIMER1_COMPA_vect) {
	static uint16_t elapsed = 0;
	step_timer++;
	servoUpdateCounter++;

	// === 서보 PWM ===
	if (++elapsed >= currentPulseWidth) {
		PORTF &= ~(1 << currentServo); // LOW
		elapsed = 0;
		currentServo = (currentServo + 1) % SERVO_COUNT;
		PORTF |= (1 << currentServo); // HIGH
		currentPulseWidth = servoPulseWidths[currentServo] / 10; // 10us 단위
	}

	// === 서보 왕복 제어 ===
	if (servoUpdateCounter >= SERVO_UPDATE_INTERVAL) {
		servoUpdateCounter = 0;
		for (uint8_t i = 0; i < SERVO_COUNT; i++) {
			if (servoDirections[i]) {
				servoPulseWidths[i] += SERVO_STEP;
				if (servoPulseWidths[i] >= SERVO_MAX_PULSE) {
					servoPulseWidths[i] = SERVO_MAX_PULSE;
					servoDirections[i] = 0;
				}
				} else {
				servoPulseWidths[i] -= SERVO_STEP;
				if (servoPulseWidths[i] <= SERVO_MIN_PULSE) {
					servoPulseWidths[i] = SERVO_MIN_PULSE;
					servoDirections[i] = 1;
				}
			}
		}
	}

	// === 스텝모터 제어 ===
	if (step_timer >= 100) { // 100 * 10us = 1ms
		step_timer = 0;

		if (left_dir != 255) rotate_stepper(&left_step_idx, left_dir);
		if (right_dir != 255) rotate_stepper(&right_step_idx, right_dir);

		uint8_t left_output = (left_dir != 255) ? step_sequence[left_step_idx] : 0;
		uint8_t right_output = (right_dir != 255) ? step_sequence[right_step_idx] : 0;
		PORTA = (right_output << 4) | left_output;

		step_count++;
		if (step_count >= 2000) {
			step_count = 0;
		}
	}
}

// ================= 메인 ======================
int main(void) {
	initIO();
	initTimer1();
	uart0_init(9600);
	currentPulseWidth = servoPulseWidths[0] / 10;
	sei(); // 전역 인터럽트 허용

	while (1) {
		char ch = uart0_receive();     // 입력 대기
		uart0_send(ch);                // 에코
		uart0_send_string("\r\n");

		switch (ch) {
			case 'w':  // 전진
			left_dir = 0;
			right_dir = 0;
			uart0_send_string("Forward\r\n");
			break;
			case 's':  // 후진
			left_dir = 1;
			right_dir = 1;
			uart0_send_string("Backward\r\n");
			break;
			case 'a':  // 좌회전
			left_dir = 1;
			right_dir = 0;
			uart0_send_string("Left Turn\r\n");
			break;
			case 'd':  // 우회전
			left_dir = 0;
			right_dir = 1;
			uart0_send_string("Right Turn\r\n");
			break;
			case ' ':  // 정지
			left_dir = 255;
			right_dir = 255;
			uart0_send_string("Stop\r\n");
			break;
			default:
			uart0_send_string("Unknown Command\r\n");
			break;
		}
	}
}

