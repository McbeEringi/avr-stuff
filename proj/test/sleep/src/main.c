#include <avr/sleep.h>
void main(){
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_mode();
}
