/*
  simharness - run an Arduino Uno firmware (ELF) in simavr with a scripted scenario.
  Logs: Serial output, digital output changes, servo pulse widths, buzzer notes (exact pitch),
  stepper step counts.  Build: gcc -O2 simharness.c -o simharness -lsimavr -lelf
  Usage: simharness firmware.elf scenario.txt seconds

  Scenario lines (times in ms):
    log D4 | servo D6 | freq D8 | count B0     -- how to watch an output pin
    sonar D9 D10                               -- emulate HC-SR04 on TRIG/ECHO pins
    <ms> pin D3 0|1                            -- drive an input pin (buttons; 1 = released)
    <ms> adc 0 <millivolts>                    -- set analog input voltage on A<n>
    <ms> dist <cm>                             -- sonar distance (999 = nothing)
    <ms> serial <text>                         -- send a line to the board's Serial (like the laptop bridge)
    <ms> serialnonl <text>                     -- the same without the newline (like some Serial Monitors)
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/avr_adc.h>
#include <simavr/avr_uart.h>
#include <simavr/sim_cycle_timers.h>

static avr_t *avr;
#define MS(c) ((double)(c) / 16000.0)

enum { W_NONE, W_LOG, W_SERVO, W_FREQ, W_COUNT };
typedef struct { char port; int bit; int mode; uint64_t riseAt; int lastPulse;
                 uint64_t winStart; int toggles; int lastFreq; long count; int level;
                 uint64_t lastToggle; int silent; } watch_t;
static watch_t W[24]; static int nW = 0;
static int injecting = 0;

typedef struct { uint32_t ms; int kind; char port; int bit; int val; char text[64]; } ev_t;
static ev_t E[512]; static int nE = 0;

static char sonarTrigP = 0, sonarEchoP = 0; static int sonarTrigB, sonarEchoB, distCm = 999;
static avr_irq_t *echoIrq;
static const char *ard(char port, int bit) {   /* AVR port/bit -> Arduino pin name */
  static char b[4][8]; static int k; k = (k + 1) % 4;
  if (port == 'D') sprintf(b[k], "D%d", bit); else if (port == 'B') sprintf(b[k], "D%d", bit + 8); else sprintf(b[k], "A%d", bit);
  return b[k]; }

static char line[256]; static int lp = 0;
static void uart_cb(struct avr_irq_t *irq, uint32_t v, void *p) {
  if (v == '\n' || lp > 250) { line[lp] = 0; printf("%9.1f ms  SERIAL  %s\n", MS(avr->cycle), line); lp = 0; }
  else if (v != '\r') line[lp++] = (char)v;
}

static avr_cycle_count_t echo_low(avr_t *a, avr_cycle_count_t when, void *p) {
  injecting = 1; avr_raise_irq(echoIrq, 0); injecting = 0; return 0; }
static avr_cycle_count_t echo_high(avr_t *a, avr_cycle_count_t when, void *p) {
  injecting = 1; avr_raise_irq(echoIrq, 1); injecting = 0;
  avr_cycle_timer_register_usec(a, distCm * 58, echo_low, NULL); return 0; }

static void pin_cb(struct avr_irq_t *irq, uint32_t v, void *param) {
  if (injecting) return;
  watch_t *w = param; uint64_t c = avr->cycle;
  if (sonarTrigP && w->port == sonarTrigP && w->bit == sonarTrigB) {
    if (w->level == 1 && v == 0 && distCm < 400) avr_cycle_timer_register_usec(avr, 450, echo_high, NULL);
  }
  if ((int)v == w->level) return;
  w->level = v;
  switch (w->mode) {
    case W_LOG: printf("%9.1f ms  PIN     %s = %u\n", MS(c), ard(w->port, w->bit), v); break;
    case W_SERVO:
      if (v) w->riseAt = c;
      else { int us = (int)((c - w->riseAt) / 16);
             if (abs(us - w->lastPulse) > 40) { printf("%9.1f ms  SERVO   %s pulse %d us (~%d deg)\n", MS(c), ard(w->port, w->bit), us, (us - 544) * 180 / (2400 - 544)); w->lastPulse = us; } }
      break;
    case W_COUNT: w->count++; break;
    case W_FREQ: {   /* exact pitch from the half-period between toggles */
      if (w->lastToggle && c - w->lastToggle < 16000 * 5) {
        int f = (int)(8000000.0 / (double)(c - w->lastToggle) + 0.5);
        if (w->silent || abs(f - w->lastFreq) * 100 > w->lastFreq * 3) {
          printf("%9.1f ms  NOTE    %s %d Hz\n", MS(c), ard(w->port, w->bit), f); w->lastFreq = f; w->silent = 0; }
      }
      w->lastToggle = c; break; }
  }
}

/* every 2 ms: report when a buzzer has gone quiet (no toggle for 5 ms) */
static avr_cycle_count_t freq_tick(avr_t *a, avr_cycle_count_t when, void *p) {
  for (int i = 0; i < nW; i++) if (W[i].mode == W_FREQ && !W[i].silent && W[i].lastToggle &&
                                    a->cycle - W[i].lastToggle > 16000 * 5) {
    printf("%9.1f ms  NOTE    %s off\n", MS(W[i].lastToggle), ard(W[i].port, W[i].bit)); W[i].silent = 1; W[i].lastFreq = 0; }
  return when + 16000 * 2;
}
static avr_cycle_count_t count_tick(avr_t *a, avr_cycle_count_t when, void *p) {
  static long last[24];
  for (int i = 0; i < nW; i++) if (W[i].mode == W_COUNT && W[i].count != last[i]) {
    printf("%9.1f ms  COUNT   %s toggled %ld times in last 500 ms\n", MS(a->cycle), ard(W[i].port, W[i].bit), W[i].count - last[i]); last[i] = W[i].count; }
  return when + 16000 * 500;
}

static int parsePin(const char *s, char *port, int *bit) {
  /* Arduino names: D0-7 -> PORTD, D8-13 -> PORTB0-5, A0-5 -> PORTC */
  int n = atoi(s + 1);
  if (s[0] == 'D' && n < 8) { *port = 'D'; *bit = n; }
  else if (s[0] == 'D') { *port = 'B'; *bit = n - 8; }
  else if (s[0] == 'A') { *port = 'C'; *bit = n; }
  else if (s[0] == 'B') { *port = 'B'; *bit = n; }
  else return 0;
  return 1;
}
static watch_t *addWatch(const char *pin, int mode) {
  watch_t *w = &W[nW++]; memset(w, 0, sizeof *w); w->silent = 1; parsePin(pin, &w->port, &w->bit); w->mode = mode;
  avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(w->port), w->bit), pin_cb, w);
  return w;
}

int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: %s fw.elf scenario seconds\n", argv[0]); return 1; }
  elf_firmware_t f; memset(&f, 0, sizeof f);
  if (elf_read_firmware(argv[1], &f)) { fprintf(stderr, "bad elf\n"); return 1; }
  strcpy(f.mmcu, "atmega328p"); f.frequency = 16000000;
  avr = avr_make_mcu_by_name("atmega328p"); avr_init(avr); avr_load_firmware(avr, &f);
  avr->log = 0;
  avr->vcc = avr->avcc = avr->aref = 5000;   /* Uno: 5 V supply and analog reference */
  uint32_t fl = 0; avr_ioctl(avr, AVR_IOCTL_UART_GET_FLAGS('0'), &fl);
  fl &= ~AVR_UART_FLAG_STDIO; avr_ioctl(avr, AVR_IOCTL_UART_SET_FLAGS('0'), &fl);
  avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT), uart_cb, NULL);

  FILE *sc = fopen(argv[2], "r"); char buf[128];
  while (fgets(buf, sizeof buf, sc)) {
    char a[16], b[16], c[16]; int n = sscanf(buf, "%15s %15s %15s", a, b, c);
    if (n < 2 || a[0] == '#') continue;
    if (!strcmp(a, "log")) addWatch(b, W_LOG);
    else if (!strcmp(a, "servo")) addWatch(b, W_SERVO);
    else if (!strcmp(a, "freq")) addWatch(b, W_FREQ);
    else if (!strcmp(a, "count")) addWatch(b, W_COUNT);
    else if (!strcmp(a, "sonar")) {
      parsePin(b, &sonarTrigP, &sonarTrigB); parsePin(c, &sonarEchoP, &sonarEchoB);
      addWatch(b, W_NONE); echoIrq = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(sonarEchoP), sonarEchoB);
    } else {
      ev_t *e = &E[nE++]; e->ms = atoi(a);
      if (!strcmp(b, "pin")) { e->kind = 0; parsePin(c, &e->port, &e->bit); sscanf(buf, "%*s %*s %*s %d", &e->val); }
      else if (!strcmp(b, "adc")) { e->kind = 1; e->bit = atoi(c); sscanf(buf, "%*s %*s %*s %d", &e->val); }
      else if (!strcmp(b, "dist")) { e->kind = 2; e->val = atoi(c); }
      else if (!strcmp(b, "serial") || !strcmp(b, "serialnonl")) { e->kind = strcmp(b, "serial") ? 4 : 3;
        char *t = strstr(buf, b) + strlen(b) + 1;
        t[strcspn(t, "\r\n")] = 0; snprintf(e->text, sizeof e->text, "%s", t); }
    }
  }
  avr_cycle_timer_register(avr, 16000 * 2, freq_tick, NULL);
  avr_cycle_timer_register(avr, 16000 * 500, count_tick, NULL);
  uint64_t end = (uint64_t)(atof(argv[3]) * 16e6); int ei = 0;
  while (avr->cycle < end) {
    while (ei < nE && avr->cycle >= (uint64_t)E[ei].ms * 16000) {
      ev_t *e = &E[ei++];
      if (e->kind == 0) {
                          /* Register the level as an externally driven pin so simavr's pull-up
                             emulation doesn't overwrite it whenever firmware writes the PORT. */
                          static uint8_t extMask[3], extVal[3]; int pi = e->port - 'B';
                          extMask[pi] |= 1 << e->bit;
                          if (e->val) extVal[pi] |= 1 << e->bit; else extVal[pi] &= ~(1 << e->bit);
                          avr_ioport_external_t ext = { .name = e->port, .mask = extMask[pi], .value = extVal[pi] };
                          avr_ioctl(avr, AVR_IOCTL_IOPORT_SET_EXTERNAL(e->port), &ext);
                          injecting = 1; avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(e->port), e->bit), e->val); injecting = 0;
                          printf("%9.1f ms  INPUT   %s <- %d\n", MS(avr->cycle), ard(e->port, e->bit), e->val); }
      else if (e->kind == 1) { avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_ADC0 + e->bit), e->val);
                               printf("%9.1f ms  INPUT   A%d <- %d mV\n", MS(avr->cycle), e->bit, e->val); }
      else if (e->kind == 2) { distCm = e->val; printf("%9.1f ms  INPUT   distance <- %d cm\n", MS(avr->cycle), distCm); }
      else { avr_irq_t *rx = avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT);
             for (char *t = e->text; *t; t++) avr_raise_irq(rx, (uint8_t)*t);
             if (e->kind == 3) avr_raise_irq(rx, '\n');
             printf("%9.1f ms  INPUT   serial <- %s%s\n", MS(avr->cycle), e->text, e->kind == 3 ? "" : "  (no newline)"); }
    }
    int st = avr_run(avr);
    if (st == cpu_Done || st == cpu_Crashed) { printf("CPU stopped (%d)\n", st); break; }
  }
  return 0;
}
