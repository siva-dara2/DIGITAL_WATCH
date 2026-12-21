/*HEADERS USED*/
#include<LPC21xx.H>
#include<stdio.h>
#include"lcd.h"
#include<stdarg.h>
#include<stdlib.h>
#include<string.h>

/*MACROS*/
#define SW1 (1<<16)
#define SW2 (1<<14)
#define SW3 (1<<15)
#define SW4 (1<<20)
#define C0  (IOPIN1&(1<<16))
#define C1  (IOPIN1&(1<<17))
#define C2  (IOPIN1&(1<<18))
#define C3  (IOPIN1&(1<<19))
#define R0  (1<<20)
#define R1  (1<<21)
#define R2  (1<<22)
#define R3  (1<<23)
#define ROAD_LEN 20
#define MIN_GAP 4
#define EXTRA_GAP 5
#define SW_PS (IOPIN0&SW1)

/*FUNCTION DECLARATION*/
void EINT_INIT(void);
void RTC_INIT(void);
void TIME_DISPLAY(void);
void SW2_isr(void)__irq;
void SW3_isr(void)__irq;
void SW4_isr(void)__irq;
void EINT_DISABLE(void);
void ALARM(void);
void STOP_WATCH(void);
void ALM_isr(void)__irq;
void ST_WATCH_isr(void)__irq;
void LCD_MYPRINTF(char *str,...);
void MENU(void);
void DRAGON_GAME(void);
void GAME_START(void);
void CREATE_SYMBOL(void);
void DISPLAY_ROAD(void);
void DISPLAY_SUN(void);
void GAME_OVER(int);
void SET_ROAD(void);
void DISPLAY_SCORE(unsigned int);
void CLEAR_MSG(void);
void DISPLAY_MSG(void);
signed char NEW_OBSTACLE(void);
int SWITCH_PRESSED(void);
void CALCULATOR(void);
unsigned char KEY_SCAN(void);

/*GLOABAL VARIABLES*/
volatile char SW1_FLAG =0;
volatile char MODE=0;
volatile char AL_FLAG=0;
volatile unsigned char mil_sec=0,sec=0,min=0;
volatile char SW1_PRESS=0;
unsigned char comp_lut[] = {
    // 0: DRAGON
    0x02,0x07,0x05,0x1F,0x15,0x1F,0x0A,0x0A,
    // 1: ROAD
    0x00,0x00,0x00,0x00,0x00,0x00,0x1F,0x1F,
    // 2: SMALL CACTUS
    0x01,0x05,0x05,0x05,0x07,0x04,0x04,0x1F,
    // 3: SUN LEFT HALF
    0x01,0x09,0x03,0x17,0x17,0x03,0x09,0x01,
    // 4: SUN RIGHT HALF
    0x10,0x12,0x18,0x1D,0x1D,0x18,0x12,0x10,
    // 5: CLOUD LEFT HALF
    0x00,0x00,0x06,0x09,0x10,0x10,0x1F,0x00,
    // 6: CLOUD RIGHT HALF
    0x00,0x00,0x0C,0x12,0x01,0x01,0x1F,0x00,
    // 7: BELL ICON
    0x04,0x0E,0x0E,0x0E,0x1F,0x00,0x04,0x00
};

char *msg[]={
	"WoW", "DUCK FLIES!", "", "FIRE", "QUACK QUACK", "GO go GO",
	"", "HEHEE", "UNSTOPABLE", ""
};
unsigned char key_lut[4][4]={
    {'7','8','9','/'},{'4','5','6','*'},{'1','2','3','-'},{'\0','0','=','+'}
};
signed char road[ROAD_LEN];
char dragon=1;
unsigned int score=0;
char msgval=2;
signed char gap=MIN_GAP;      // MOVED OUT OF NEW_OBSTACLE SO IT CAN BE RESET
int main(){
	LCD_INIT();
 	RTC_INIT();
 	CREATE_SYMBOL();
	EINT_INIT();
	//LCD_COMMAND(0X80);
	//LCD_STR("SMART WATCH");
 	while(1){
	if((IOPIN0 & SW1) == 0)
{
    delay_ms(50);

    if((IOPIN0 & SW1) == 0)
    {
        MENU();

        while((IOPIN0 & SW1) == 0);
        delay_ms(100);
    }
}
 	TIME_DISPLAY();
	if(MODE){
		switch(MODE){
		case 1: ALARM();       break;
		case 2: STOP_WATCH();  break;
		case 3: CALCULATOR();  break;
		case 4: DRAGON_GAME(); break;
		}
		LCD_COMMAND(0X01);		// clear old screen before the clock returns
	}
	 delay_ms(200);
 	}
}

void MENU(void){
	EINT_DISABLE();
	delay_ms(300);               // let go of SW1
	LCD_COMMAND(0X01);
	LCD_COMMAND(0X80); 
	LCD_STR("1.ALARM");
	LCD_COMMAND(0XC0); 
	LCD_STR("2.STOPWATCH");
	LCD_COMMAND(0X94); 
	LCD_STR("3.CALCULATOR");
	LCD_COMMAND(0XD4); 
	LCD_STR("4.GAMES");
	delay_ms(500);
	while((IOPIN0&SW1)==0);		// wait for SW1 release
	MODE=0;
	EXTINT=0X0F;				// clear old edges
	EINT_INIT();
	while(MODE==0){				// keep menu until a choice is made
		if((IOPIN0&SW1)==0){
			delay_ms(50);
			while((IOPIN0&SW1)==0);
			MODE=1;				// SW1 = alarm
		}
	}
}
void RTC_INIT(){
	ILR=0X03;
	CCR=0X03;
	PREINT=(15000000/32768)-1;
	PREFRAC=15000000-((PREINT+1)*32768);
	SEC=0;
	MIN=50;
	HOUR=16;
	DOM=30;
	MONTH=10;
	YEAR=2026;
	CCR=0X01;
}

void TIME_DISPLAY(void)
{
    static unsigned int previous_sec = 255;
    unsigned int ct_0, ct_1;
    char buf[20], buf1[20];

    ct_0 = CTIME0;
    ct_1 = CTIME1;

    // Update display only when seconds change
    if(previous_sec == (ct_0 & 0x3F))
        return;

    previous_sec = ct_0 & 0x3F;

    sprintf(buf, "%02u:%02u:%02u",
            (ct_0 >> 16) & 0x1F,
            (ct_0 >> 8) & 0x3F,
            ct_0 & 0x3F);

    LCD_COMMAND(0xC6);
    delay_ms(2);
    LCD_STR(buf);
    delay_ms(2);

    sprintf(buf1, "%02u:%02u:%04u",
            ct_1 & 0x1F,
            (ct_1 >> 8) & 0x0F,
            (ct_1 >> 16) & 0x0FFF);

    LCD_COMMAND(0x99);
    delay_ms(2);
    LCD_STR(buf1);
    delay_ms(2);

    LCD_COMMAND(0xD4);
    delay_ms(2);
    LCD_STR("MENU               ");
    delay_ms(2);
}

void EINT_INIT(void)
{
    PINSEL0 |= 0xA0000000;

    // P0.16 as GPIO, P0.20 as EINT3
    PINSEL1 = (PINSEL1 & ~0x00000003) | 0x00000300;

    VICIntSelect = 0x00;

    // EINT1
    VICVectCntl0 = (1<<5) | 15;
    VICVectAddr0 = (unsigned int)SW2_isr;

    // EINT2
    VICVectCntl1 = (1<<5) | 16;
    VICVectAddr1 = (unsigned int)SW3_isr;

    // EINT3
    VICVectCntl2 = (1<<5) | 17;
    VICVectAddr2 = (unsigned int)SW4_isr;

    // RTC alarm interrupt
    VICVectCntl3 = (1<<5) | 13;
    VICVectAddr3 = (unsigned int)ALM_isr;

    EXTMODE = 0x0E;
    EXTPOLAR = 0x00;

    VICIntEnable = (1<<13) | (1<<15) |
                   (1<<16) | (1<<17);
}

void SW2_isr()__irq{
	EXTINT=0X02;
	MODE=2;
	//if(SW1_FLAG) MODE=2;
	VICVectAddr=0;
}

void SW3_isr()__irq{
	EXTINT=0X04;
	MODE=3;
	VICVectAddr=0;
}

void SW4_isr()__irq{
	EXTINT=0X08;
	MODE=4;
	VICVectAddr=0;
}

void EINT_DISABLE(){
	VICIntEnClr=0xffffffff;
	PINSEL0=0X00;
	PINSEL1=0X00;
}
void ALARM(void){

	char count=0;

	//char str[30];

	EINT_DISABLE();
	delay_ms(500);
	LCD_COMMAND(0X01);

	LCD_COMMAND(0X80);

	LCD_STR("SET ALARM FOR");

	LCD_COMMAND(0XC0);

	LCD_STR("HOUR");

	while(1){

	

		if((IOPIN0&SW1)==0){
		delay_ms(100);
		++count;
		if(count==24)count=0;
		LCD_COMMAND(0XC5);
		LCD_MYPRINTF("%02d",count);
		while((IOPIN0&SW1)==0);
		delay_ms(100);
		}

		if((IOPIN0&SW2)==0){
		delay_ms(100);
		while((IOPIN0&SW2)==0);
		delay_ms(100);
		break;

		}

	}

	ALHOUR=count;

	count=0;

	LCD_COMMAND(0X94);

	LCD_STR("MIN");

	while(1){

	

		if((IOPIN0&SW1)==0){
		delay_ms(100);
		++count;
		if(count==60)count=0;
		LCD_COMMAND(0X99);
		LCD_MYPRINTF("%02d",count);
		while((IOPIN0&SW1)==0);
		delay_ms(100);
		}

		if((IOPIN0&SW2)==0){
		delay_ms(100);
		while((IOPIN0&SW2)==0);
		delay_ms(100);
		break;

		}

	}

	ALMIN=count;

	count=0;

	ALSEC=0;

	AL_FLAG=1;

	LCD_COMMAND(0X01);

	LCD_COMMAND(0XC5);

	LCD_STR("ALARM IS SET");

	AMR=0XF8;
	MODE=0;
	delay_ms(750);
	EINT_INIT();
	return;

}
void ALM_isr(void)__irq{
	unsigned int i;

	EINT_DISABLE();                    // makes SW1 a plain GPIO input
	ILR=0X03;                          // clear RTC interrupt flag
	AMR=0XFF;                          // stop it re-triggering (see note below)

	IODIR0|=(1<<21);
	PINSEL1=0x400;                     // P0.21 = PWM5
	PWMTCR=0X02;
	PWMMR0=15000000-1;
	PWMMR5=7500000-1;
	PWMMCR=0X02;
	PWMLER=0X21;
	PWMPCR=0X2000;
	PWMTCR=0X09;

	LCD_COMMAND(0X01);
	LCD_COMMAND(0X80); LCD_STR("ALARM!");

	while((IOPIN0&SW1)!=0){            // runs until SW1 is pressed
		LCD_COMMAND(0X90); LCD_DATA(' ');
		for(i=0;i<20 && (IOPIN0&SW1);i++) delay_ms(10);   // 200 ms, but checks SW1
		LCD_COMMAND(0X90); LCD_DATA(7);
		for(i=0;i<20 && (IOPIN0&SW1);i++) delay_ms(10);
	}

	PWMTCR=0X02;                       // stop PWM
	PWMPCR=0;
	PINSEL1=0;                         // P0.21 back to GPIO
	IODIR0|=(1<<21);
	IOCLR0=(1<<21);                    // drive pin low = buzzer off
	AL_FLAG=0;

	delay_ms(100);
	while((IOPIN0&SW1)==0);            // wait for SW1 release
	delay_ms(100);

	LCD_COMMAND(0X01);
	EXTINT=0X0F;                       // clear false edges
	EINT_INIT();
	VICVectAddr=0;
}

void STOP_WATCH(void){
	int i=0;
	sec=min=mil_sec=0;
	LCD_COMMAND(0X01);
	delay_ms(500);
	EINT_DISABLE();
	VICIntSelect=0x00;
	VICVectCntl0=(1<<5)|5;
	VICVectAddr0=(unsigned int)ST_WATCH_isr;
	VICIntEnable=1<<5;
	T1MCR=0X03;
	T1MR0=150000-1;
	LCD_COMMAND(0XC5);
	LCD_MYPRINTF("%02d:%02d:%02d",min,sec,mil_sec);
	while(1){
		if((IOPIN0&SW1)==0){
		while((IOPIN0&SW1)==0);
		T1TCR=0X01;
		break;
		}
	}
	delay_ms(250);
	while(1){
	LCD_COMMAND(0XC5);
	LCD_MYPRINTF("%02d:%02d:%02d",min,sec,mil_sec);
		if((IOPIN0&SW1)==0){
		while((IOPIN0&SW1)==0);
		T1TCR=0X03;
		T1TCR=0X00;
		break;
		}
	}
	VICVectCntl0=0;
	VICVectAddr0=0;
	VICIntEnClr=1<<5;
	for(i=0;i<3;i++){
	LCD_COMMAND(0X01);
	LCD_COMMAND(0XC5);
	LCD_MYPRINTF("%02d:%02d:%02d",min,sec,mil_sec);
	delay_ms(400);
	}
	MODE=0;
	while((IOPIN0&SW2)!=0);		// SW2 to exit
	while((IOPIN0&SW2)==0);
	delay_ms(100);
	EXTINT=0X0F;
	EINT_INIT();				// switch interrupts back on
}

void ST_WATCH_isr(void)__irq{	
	T1IR=0X01;
	if(++mil_sec>=100){
	mil_sec=0;
	if(++sec>=60){
	sec=0;
	if(++min>=60)min=0;
	}
	}
	VICVectAddr=0;	
}

void LCD_MYPRINTF(char *str,...){
	int i,len;
	char c;
	char buf[30];
	float f;
	char *a;
	int zero_pad,wid;

	va_list ap;
	va_start(ap,str);
	while(*str){
	if(*str!='%'){
		LCD_DATA(*str++);
		continue;
	}else{
		str++;
		zero_pad=0;
		wid=0;
		if(*str=='0'){
		zero_pad=1;
		str++;
		}
		while((*str>=48)&&(*str<=57)){
			wid=wid*10+(*str-'0');
			str++;
		}
		switch(*str){
			case 'd':
					i=(int)va_arg(ap,int);
					sprintf(buf,"%d",i);
					len=0;
					while(buf[len]!='\0')len++;
					if(zero_pad&&wid>len){
						for(i=0;i<(wid-len);i++)
						LCD_DATA(zero_pad?'0':' ');
					}
					LCD_STR(buf);
					break;
			case 'c':
					c=(char)va_arg(ap,int);
					LCD_DATA(c);
					break;
			case 'f':
					f=va_arg(ap,double);
					LCD_FLOAT(f);
					break;
			case 's':
					a=va_arg(ap,char *);
					LCD_STR(a);
					break;
			case '%':
					LCD_DATA('%');
					break;
		}
		str++;
	}
	}
	va_end(ap);
}
void DRAGON_GAME(void){       
	int i;
	char now,prev=1;
	EINT_DISABLE();
	memset(road,0,ROAD_LEN);
	dragon=1;
	score=0;
	msgval=2;
	gap=MIN_GAP;

	LCD_COMMAND(0X01);		//CLEAR THE DISPLAY
	//CREATE_SYMBOL();
	GAME_START();
	DISPLAY_SUN();
	DISPLAY_ROAD();
	srand(SEC*60+MIN);

	while(1){
	i=0;
	if(score==9999){		//IF THE SCORE REACHES ITS MAXIMUM VALUE THAN
	GAME_OVER(score);		//TO DISPLAY THE SCORE AND CLOSE THE GAME
	break;
	}
	DISPLAY_SCORE(score);
	SET_ROAD();				//CONTINOUSLY UPDATING THE ARRAY VALUES WITH THE ROAD AND OBSTACLES

	if(dragon+road[0]==0){	//TO CHECK WEATHER THE UPDATED OBSTACLE VALUES ARE COLLIDED WITH DRAGON
	GAME_OVER(score);		//THAN CALL GAME_OVER FUNCTION AND DISPLAY THE SCORE
	break;
	}
	DISPLAY_ROAD();			//TO DISPLAY THE CHARACTER AND ROAD
	if(dragon==2)dragon=1;
	for(;i<25;i++)
	{
		delay_ms(20);
		now=SWITCH_PRESSED();
		if(now&&!prev){			// one press = one jump
		dragon=2;
		}
		prev=now;
	}
	score++;
	}

	LCD_COMMAND(0X01);
	while((IOPIN0&SW2)==0);
	delay_ms(1000);
	EINT_INIT();
	MODE=0;
}

void GAME_START(void){
	int i=3;
	LCD_COMMAND(0XC4);		//TO SELECT SECOND ROW FIFTH COLUMN
	LCD_STR("GAME STARTS");
	while(i){
	LCD_COMMAND(0X9C);		//TO SELECT THIRD ROW NINTH COLUMN
	LCD_INT(i--);			//TO DISPLAY THE VALUE 3 2 1
	delay_ms(1000);
	}
	LCD_COMMAND(0X01);		//TO CLEAR THE DISPLAY
}

void CREATE_SYMBOL(void){
	unsigned char i;
	LCD_COMMAND(0X40);		//TO SELECT THE CGRAM STARTING ADDRESS
	for(i=0;i<64;i++){
	LCD_DATA(comp_lut[i]);	//TO WRITE INTO THE CGRAM MEMORY BYTE BY BYTE
	}
	LCD_COMMAND(0X80);		//GO BACK TO DDRAM
}

void DISPLAY_ROAD(void){
	unsigned char i=0xD4;	//TO SELECT FOUTH ROW FIRST COLUMN
	LCD_COMMAND(i);
	if(dragon==1){
	LCD_DATA(0);
	}else{
	LCD_DATA(road[0]==0? 1: 2);
	}
	for(i=1;i<ROAD_LEN;i++){
	LCD_DATA(road[i]==0? 1: 2);
	}
	LCD_COMMAND(0X94);
	if(dragon==2){
	LCD_DATA(0);			//IF THE SWITCH IS PRESSED DISPLAY THE DRAGON ON THE THIRD ROW FIRST COLUMN
	DISPLAY_MSG();
	msgval=2;
	}else{
	LCD_DATA(' ');
	if(msgval==0)CLEAR_MSG();
	if(msgval>0)msgval--;
	}
}

void DISPLAY_MSG(void){
	LCD_COMMAND(0XC1);
	LCD_STR(msg[score%10]);
}

void CLEAR_MSG(void){
	unsigned char i;
	LCD_COMMAND(0XC1);
	for(i=0;i<18;i++)LCD_DATA(' ');
}

void GAME_OVER(int score){
	delay_ms(250);
	LCD_COMMAND(0X01);
	LCD_COMMAND(0XC4);
	LCD_STR("GAME OVER");
	LCD_COMMAND(0X9B);
	LCD_INT(score);
	delay_ms(1000);
}

void SET_ROAD(){
	signed char i=0;
	for(i=0;i<ROAD_LEN-1;i++){
	road[i]=road[i+1];		//TO LEFT SHIFT THE VALUES OF THE ARRAY
	}
	road[ROAD_LEN-1]=NEW_OBSTACLE();
}

signed char NEW_OBSTACLE(void){
	if(gap>0){
	gap--;
	return 0;
	}
	gap=MIN_GAP+(rand()%EXTRA_GAP);
	return -1;
}

int SWITCH_PRESSED(){
	if(SW_PS==0){
		return 1;
	}else{
		return 0;
	}
}

void DISPLAY_SUN(void){
	LCD_COMMAND(0X80);
	LCD_DATA(3);
	LCD_DATA(4);

	LCD_COMMAND(0X8C);
	LCD_DATA(5);
	LCD_DATA(6);
}

void DISPLAY_SCORE(unsigned int n){
	LCD_COMMAND(0X90);
	LCD_INT(n);
}

void CALCULATOR(void){
	unsigned char k,sym;
	int i,a,b,res;
	EINT_DISABLE();
	delay_ms(300);
	l1:
	LCD_COMMAND(0X01);
	LCD_COMMAND(0XC5);
	LCD_STR("CALCULATOR");
	delay_ms(500);
	LCD_COMMAND(0X01);
	a=b=res=i=0;
	while(1){
		k=KEY_SCAN();
		if(k>='0'&&k<='9'){
		   if(i<4){
		   		a=a*10+(k-'0');
				LCD_DATA(k);
				i++;
		   }
		}else if(k=='+'||k=='-'||k=='*'||k=='/'){
			sym=k;
			LCD_DATA(k);
			break;
		}
	}
	i=0;
	while(1){
		k=KEY_SCAN();
		if(k>='0'&&k<='9'){
		   if(i<4){
		   		b=b*10+(k-'0');
				LCD_DATA(k);
				i++;
		   }
		}else if(k=='='){
			LCD_DATA(k);
			break;
		}
	}
	switch(sym){
		case '+':
				res=a+b;
				break;
		case '-':
				res=a-b;
				break;
		case '*':
				res=a*b;
				break;
		case '/':
				if(b==0){
				res=0;
				}else
				res=a/b;
				break;
		default: 
				res=0;
				break;			
	}
	LCD_COMMAND(0X01);
	LCD_COMMAND(0X80);
	if(sym=='/'&&b==0) LCD_STR("ERROR: DIVIDE BY 0");
	else LCD_MYPRINTF("%d",res);
	delay_ms(1000);
	LCD_COMMAND(0X01);
	LCD_COMMAND(0XC4);
	LCD_STR("0 = AGAIN");
	if(KEY_SCAN()=='0')goto l1;
	MODE=0;
	EINT_INIT();
}

unsigned char KEY_SCAN(void){
	
	unsigned char row_val,col_val;
	PINSEL2|=0X00000000;
	IODIR1 |=R0|R1|R2|R3;
	IODIR1 &= ~(0x0F<<16);		// P1.16-P1.19 as inputs
	while(1){
		IOCLR1=R0|R1|R2|R3;
		
		while((C0&&C1&&C2&&C3)==1);
		IOCLR1=R0;
		IOSET1=R1|R2|R3;
		if((C0&&C1&&C2&&C3)==0){
		row_val=0;
		break;
		}
		IOCLR1=R1;
		IOSET1=R0|R2|R3;
		if((C0&&C1&&C2&&C3)==0){
		row_val=1;
		break;
		}
		IOCLR1=R2;
		IOSET1=R1|R3|R0;
		if((C0&&C1&&C2&&C3)==0){
		row_val=2;
		break;
		}
		IOCLR1=R3;
		IOSET1=R1|R2|R0;
		if((C0&&C1&&C2&&C3)==0){
		row_val=3;
		break;
		}
	}
	if(C0==0)col_val=0;
	else if(C1==0)col_val=1;
	else if(C2==0)col_val=2;
	else if(C3==0)col_val=3;
	delay_ms(250);
	while((C0&&C1&&C2&&C3)==0);
	return key_lut[row_val][col_val];
}