#include <stddef.h>
#include <avr/io.h>
#include <util/delay.h>

#define TERM 0xa0


#define F_SCL 200000UL
#define TWI_BAUD(X) (((F_CPU/(X))-10)/2)
#define LCD_ADDR 0x7c

void wait(){while(!(TCB0.INTFLAGS&TCB_CAPT_bm));TCB0.INTFLAGS=1;}


const uint8_t neko[]={200, 186, 198, 197, 218, 217, 214, TERM};
const uint8_t nyan[]={198, 172, 176, 221, TERM};
static void _TWI_wait(){
	while(!(TWI0.MSTATUS&(TWI_WIF_bm|TWI_BUSERR_bm|TWI_ARBLOST_bm)));
	if(TWI0.MSTATUS&(TWI_BUSERR_bm|TWI_ARBLOST_bm))
		TWI0.MSTATUS=TWI_BUSERR_bm|TWI_ARBLOST_bm;
}
static void TWI_begin(){TWI0.MSTATUS=TWI_BUSSTATE_IDLE_gc;TWI0.MADDR=LCD_ADDR;_TWI_wait();}
static void TWI_write(uint8_t x){TWI0.MDATA=x;_TWI_wait();}
static void TWI_end(){TWI0.MCTRLB=TWI_MCMD_STOP_gc;}

static void send(const uint8_t *cmds,const uint8_t *data){
	TWI_begin();
	if(cmds){for(;*cmds;++cmds){
		TWI_write(data||*(cmds+1)?0x80:0);TWI_write(*cmds);
		if(*cmds>>3==0b1101)_delay_ms(200);else if(*cmds==1)_delay_ms(2);else _delay_us(30);
	}}
	if(data){TWI_write(0x40);for(;*data!=TERM;data++)TWI_write(*data);}
	TWI_end();
}


static void send_contrast(uint8_t c){send((const uint8_t[]){0x39,0x70|(c&0xf),0x54|((c>>4)&3),0x38,0},NULL);}
static void send_init(){
	_delay_ms(50);
	send((const uint8_t[]){0x39,0x14,0x6c,0x38,0x0c,0x01,0x02,0},NULL);
	send_contrast(0x26);
}
static uint8_t cursor(uint8_t x,uint8_t y){return 0x80|(y<<6)|(x&0xf);}
static void cgram(uint8_t i,const uint8_t *w){
	TWI_begin();
	TWI_write(0x80);TWI_write(0x40|((i&7)<<3));
	TWI_write(0x40);for(uint8_t j=0;j<8;++j)TWI_write(w[j]);
	TWI_end();
}

int main() {
	_PROTECTED_WRITE(CLKCTRL_MCLKCTRLB,0);
	PORTA.DIRSET=1<<3;
	// PORTB.DIRSET=MD_A|MD_B;

	PORTA.PIN7CTRL=PORT_PULLUPEN_bm;

	TCB0.CTRLA=TCB_ENABLE_bm;
	TCB0.CCMP=F_CPU/4e4-1;// 40kHz

	TWI0.MBAUD=TWI_BAUD(F_SCL);
	TWI0.MCTRLA=TWI_ENABLE_bm;
	send_init();

	// send((uint8_t[]){cursor(0,0),0},"hello!\xa0");
	send((uint8_t[]){cursor(0,0),0},neko);
	send((uint8_t[]){cursor(8,1),0},nyan);
	send(NULL,nyan);

	while(1);
}
