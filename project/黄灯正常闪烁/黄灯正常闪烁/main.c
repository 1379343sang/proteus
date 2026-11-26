#include <reg51.h>				//头文件
#define uchar unsigned char
#define uint  unsigned int		//宏定义

uchar data buf[4];					//秒显示的变量
uchar data sec_dx=20;  			//东西数默认
uchar data sec_nb=25;			//南北默认值
uchar data set_timedx=20;		//设置东西方向的时间
uchar data set_timenb=25;		//设置南北方向的时间
int n;
uchar data countt0;//定时器0中断次数
uchar data uart_rx_data;
uchar data light_state=0;
bit uart_rx_ready=0;
//定义6组开关
sbit  k4=P3^7;      //切换南北和东西状态
sbit  k1=P3^5;		//时间加
sbit  k2=P3^6;		//时间减
sbit  k3=P3^4;		//正常模式
sbit  k5=P3^3;		//紧急模式
sbit  k6=P1^5;//夜间模式
sbit  k7=P3^2;//切换模式

sbit Red_nb=P2^6;		//南北红灯标志
sbit Yellow_nb=P2^5;	//南北黄灯标志
sbit Green_nb=P2^4;     //南北绿灯标志

sbit Red_dx=P2^3;		//东西红灯标志
sbit Yellow_dx=P2^2;	//东西黄灯标志
sbit Green_dx=P2^1;		//东西绿灯标志
sbit Left_nb = P2^7;   //南北左转绿灯
sbit Left_dx = P2^0;   //东西左转绿灯
		
bit dx_nb=0;			//东西南北控制位
bit shansuo=0;			//闪烁标志位
bit yejian=0;			//夜间黄灯闪烁标志位
bit force_dir=0;			//紧急模式强制方向
bit emergency_mode=0;		//紧急模式最高优先级标志
uchar code table[11]={	//共阴极字型码
	0x3f,  //--0
	0x06,  //--1
	0x5b,  //--2
	0x4f,  //--3
	0x66,  //--4
	0x6d,  //--5
	0x7d,  //--6
	0x07,  //--7
	0x7f,  //--8
	0x6f,  //--9
	0x00   //--NULL
};
uchar turn_mode = 0;      //0=1100  1=1001  2=0100

//函数的声明部分
void delay(int ms);			//延时子程序
void key();					//按键扫描子程序
void display();				//显示子程序
void logo();   				//开机LOGO
void turn_control(void);   //左转模式控制函数
void action_p32(void);
void action_p33(void);
void action_p34(void);
void action_p35(void);
void action_p36(void);
void action_p37(void);
void action_p15(void);
void uart_process(void);
void uart_send_char(uchar dat);
void uart_send_string(char code *str);
void uart_send_2digit(uchar dat);
void uart_report(void);
//主程序
void main()
{
	TMOD=0X21;					//T0方式1，T1方式2（串口波特率）
	TH0=0X3C;					//定时器0置初值 0.05S
	TL0=0XB0;
	PCON&=0X7F;					//SMOD=0
	SCON=0X50;					//串口方式1，允许接收，8N1
	TH1=0XF4;					//11.0592MHz、2400bps
	TL1=0XF4;
	RI=0;
	TI=0;
	EA=1;						//开总中断
	ET0=1;						//定时器0中断开启
	ET1=0;					   //定时器1只作为串口波特率发生器
	ES=1;						//开启串口接收中断
	TR0=1;						//启动定时0
	TR1=1;						//启动定时1
    logo();						//开机初始化
	P2=0X00;
	turn_control();				//默认东西方向直行加左转，南北红灯
    sec_nb=sec_dx+5; 			//默认南北通行时间比东西多5秒
	while(1)					  //主循环
	{	 
		key(); 					//调用按键扫描程序
		uart_process();			//处理串口命令
		/* 紧急模式优先级最高，覆盖所有正常灯态 */
		if(emergency_mode==1)
		{
			TR0=0;
			yejian=0;
			shansuo=0;
			sec_dx=0;
			sec_nb=0;
			if(force_dir==0)
				light_state=0x18;	//强制南北，东西红灯
			else
				light_state=0x42;	//强制东西，南北红灯
			P2=light_state;
		}
		display(); 				//调用显示程序
	}	
}
//函数的定义部分
void action_p35(void)
{
	bit special_mode;
	special_mode=(emergency_mode==1 || yejian==1 || shansuo==1);

	/* 根据当前或最近一次绿灯方向增加设定时间 */
	if(dx_nb==0)
		set_timedx++;
	else
		set_timenb++;
	if(set_timenb==100)
		set_timenb=1;
	if(set_timedx==100)
		set_timedx=1;

	/* 特殊状态只修改设定值，不改变灯态和剩余时间 */
	if(special_mode)
		return;

	TR0=0;
	P2=0x00;
	if(dx_nb==1)
	{
		Red_nb=1;
		Yellow_nb=1;
		Green_nb=1;
		light_state=0x70;
	}
	else
	{
		Red_dx=1;
		Yellow_dx=1;
		Green_dx=1;
		light_state=0x0E;
	}
	/* 对向红灯始终比当前绿灯多5秒 */
	if(dx_nb==0)
	{
		sec_dx=set_timedx;
		sec_nb=set_timedx+5;
	}
	else
	{
		sec_nb=set_timenb;
		sec_dx=set_timenb+5;
	}
}

void action_p36(void)
{
	bit special_mode;
	special_mode=(emergency_mode==1 || yejian==1 || shansuo==1);

	/* 根据当前或最近一次绿灯方向减少设定时间 */
	if(dx_nb==0)
		set_timedx--;
	else
		set_timenb--;
	if(set_timenb==0)
		set_timenb=99;
	if(set_timedx==0)
		set_timedx=99;

	/* 特殊状态只修改设定值，不改变灯态和剩余时间 */
	if(special_mode)
		return;

	TR0=0;
	P2=0x00;
	if(dx_nb==1)
	{
		Red_nb=1;
		Yellow_nb=1;
		Green_nb=1;
		light_state=0x70;
	}
	else
	{
		Red_dx=1;
		Yellow_dx=1;
		Green_dx=1;
		light_state=0x0E;
	}
	/* 对向红灯始终比当前绿灯多5秒 */
	if(dx_nb==0)
	{
		sec_dx=set_timedx;
		sec_nb=set_timedx+5;
	}
	else
	{
		sec_nb=set_timenb;
		sec_dx=set_timenb+5;
	}
}

void action_direction(void)
{
	if(emergency_mode==1)
		return;

	/* 正常绿灯运行时切换南北、东西方向 */
	if(TR0==1 && yejian==0)
	{
		if(shansuo==0)
		{
			dx_nb=!dx_nb;
			if(dx_nb==0)
			{
				sec_dx=set_timedx;
				sec_nb=set_timedx+5;
			}
			else
			{
				sec_nb=set_timenb;
				sec_dx=set_timenb+5;
			}
			turn_control();
		}
	}
	else
	{
		TR0=1;
		yejian=0;
		shansuo=0;
		countt0=0;
		if(dx_nb==0)
		{
			sec_dx=set_timedx;
			sec_nb=set_timedx+5;
		}
		else
		{
			sec_nb=set_timenb;
			sec_dx=set_timenb+5;
		}
		turn_control();
	}
}

void action_emergency(void)
{
	emergency_mode=1;
	TR0=0;
	yejian=0;
	shansuo=0;
	countt0=0;
	P2=0x00;
	force_dir=!force_dir;
	if(force_dir==0)
	{
		/* 强制南北通行，东西红灯 */
		Green_nb=1;
		Red_dx=1;
		light_state=0x18;
	}
	else
	{
		/* 强制东西通行，南北红灯 */
		Green_dx=1;
		Red_nb=1;
		light_state=0x42;
	}
	sec_dx=0;
	sec_nb=0;
}

void action_normal(void)
{
	bit reload_time;
	emergency_mode=0;
	reload_time=(TR0==0 || yejian==1 || sec_dx==0 || sec_nb==0);
	TR0=1;
	yejian=0;
	shansuo=0;
	countt0=0;
	if(reload_time)
	{
		if(dx_nb==0)
		{
			sec_dx=set_timedx;
			sec_nb=set_timedx+5;
		}
		else
		{
			sec_nb=set_timenb;
			sec_dx=set_timenb+5;
		}
	}
	turn_control();
}

/* 最终按键映射：P3.3紧急、P3.4正常、P3.7方向切换 */
void action_p33(void)
{
	action_emergency();
}

void action_p34(void)
{
	action_normal();
}

void action_p37(void)
{
	action_direction();
}

void action_p32(void)
{
	if(TR0==1 && yejian==0)
	{
		turn_mode++;
		if(turn_mode>=3)
			turn_mode=0;
		if(shansuo==0)
			turn_control();
	}
}

void action_p15(void)
{
	TR0=1;						//Timer0负责夜间黄灯闪烁
	P2=0x00;
	TR1=1;						//Timer1保持串口波特率
	yejian=1;
	shansuo=0;
	countt0=0;
	Yellow_nb=1;
	Yellow_dx=1;
	light_state=0x24;
	sec_dx=0;
	sec_nb=0;
}

void key(void)	//按键扫描子程序
{	 
	if(k1!=1)							//当K1(时间加)按下时
	{
		display();       				//调用显示，用于延时消抖
		if(k1!=1)							//如果确定按下
		{
			action_p35();
		  	do
		 	{ 
				display();				 //调用显示，用于延时
			}
			while(k1!=1);			 //等待按键释放
		}
	}

	if(k2!=1)							//当K2(时间减)按键按下时
	{		
		display();       				//调用显示，用于延时消抖  
		if(k2!=1)						//如果确定按下
		{	
			action_p36();
		  	do	
		    { 
				display();       		//调用显示，用于延时
			}
			while(k2!=1);			   //等待按键释放
		}
	}

	if(k3!=1)							//P3.4：恢复正常模式
	{
		display();						//调用显示，用于延时消抖
		if(k3!=1)						//如果确定按下
		{
			action_p34();

			do
			{
				display();
			}
			while(k3!=1);			//等待释放，防止长按重复切换
		}
	}
	 
	if(k4!=1)							//P3.7：切换南北和东西状态
    {
		display();       				//调用显示，用于延时消抖
		if(k4!=1)						//如果确定按下
		{ 
			action_p37();
			do
			{
				display(); 			   //调用显示，用于延时
			}				
			while(k4!=1);			  //等待按键释放
		}
	}	

	if(k5!=1)							//P3.3：紧急模式
	{
		display();       				//调用显示，用于延时消抖
	   	if(k5!=1)						//如果确定按下
	   	{ 	
			action_p33();
			do
			{
				display(); 				//调用显示，用于延时
			}	
			while(k5!=1);			//等待按键释放	
	   	}
	}
	if(k6!=1)							//当K6（夜间模式）按下 
	{
	   	display();       				//调用显示，用于延时消抖 
	   	if(k6!=1)						//如果确定按下
	   	{	
			action_p15();
			do
			{
				display(); 			  //调用显示，用于延时
			}	
			while(k6!=1);			//等待按键释放	
	    	}
	}

	/* K7：正常运行时循环切换 1100、1001、0100 */
	if(k7!=1 && TR0==1 && yejian==0)
	{
		display();					//延时消抖
		if(k7!=1 && TR0==1 && yejian==0)
		{
			action_p32();

			do
			{
				display();
			}
			while(k7!=1);			//等待释放，防止长按连续切换
		}
	}
}

void uart_process(void)
{
	uchar cmd;
	if(uart_rx_ready==0)
		return;

	ES=0;
	cmd=uart_rx_data;
	uart_rx_ready=0;
	ES=1;

	switch(cmd)
	{
		case '1': action_p32(); break;
		case '2': action_p33(); break;
		case '3': action_p34(); break;
		case '4': action_p35(); break;
		case '5': action_p36(); break;
		case '6': action_p37(); break;
		case '7': uart_report(); break;
		case '8': action_p15(); break;
		default: break;
	}
}

void uart_send_char(uchar dat)
{
	/* 发送时暂关串口中断，由主程序直接等待TI */
	ES=0;
	TI=0;
	SBUF=dat;
	while(TI==0);
	TI=0;
	ES=1;
}

void uart_send_string(char code *str)
{
	while(*str!='\0')
	{
		uart_send_char(*str);
		str++;
	}
}

void uart_send_2digit(uchar dat)
{
	uart_send_char(dat/10+'0');
	uart_send_char(dat%10+'0');
}

void uart_report(void)
{
	uchar p2_now;
	uchar remain_nb;
	uchar remain_dx;
	uchar setting_nb;
	uchar setting_dx;

	/* 快照保证同一次查询的灯态和时间来自同一时刻 */
	EA=0;
	p2_now=light_state;
	/* 数码管实际方向与内部变量名相反，串口按路口实际方向输出 */
	remain_nb=sec_dx;
	remain_dx=sec_nb;
	/* SET同时返回当前绿灯和对向红灯的有效设定时间 */
	if(dx_nb==0)
	{
		setting_nb=set_timedx;
		setting_dx=set_timedx+5;
	}
	else
	{
		setting_dx=set_timenb;
		setting_nb=set_timenb+5;
	}
	EA=1;

	uart_send_string("LIGHT NB=");
	uart_send_char((p2_now&0x01)?'1':'0');
	uart_send_char((p2_now&0x02)?'1':'0');
	uart_send_char((p2_now&0x04)?'1':'0');
	uart_send_char((p2_now&0x08)?'1':'0');
	uart_send_string(" DX=");
	uart_send_char((p2_now&0x80)?'1':'0');
	uart_send_char((p2_now&0x10)?'1':'0');
	uart_send_char((p2_now&0x20)?'1':'0');
	uart_send_char((p2_now&0x40)?'1':'0');
	uart_send_string("\r\n");

	uart_send_string("REMAIN NB=");
	uart_send_2digit(remain_nb);
	uart_send_string(" DX=");
	uart_send_2digit(remain_dx);
	uart_send_string("\r\n");

	uart_send_string("SET NB=");
	uart_send_2digit(setting_nb);
	uart_send_string(" DX=");
	uart_send_2digit(setting_dx);
	uart_send_string("\r\n");
}

void serial_isr(void) interrupt 4 using 2
{
	if(RI)
	{
		RI=0;
		uart_rx_data=SBUF;
		uart_rx_ready=1;
	}
	if(TI)
		TI=0;
}
// K7键用于切换左转状态（1100, 1001, 0100）
/* K7：切换左转状态
   0：直行+左转
   1：仅左转
   2：仅直行
*/
/*---------------- K7 左转模式切换 ----------------*/

void turn_control(void)
{
	/* 黄灯闪烁时不能用转弯模式覆盖当前灯态 */
	if(shansuo==1)
		return;

	if(dx_nb==0)					//东西方向放行，南北保持红灯
	{
		if(turn_mode==0)			//1100：直行加左转
			light_state=0x43;		//南北红，东西左转+直行
		else if(turn_mode==1)		//1001：只能左转
			light_state=0x49;		//南北红，东西左转+红
		else						//0100：只能直行
			light_state=0x42;		//南北红，东西直行
	}
	else						//南北方向放行，东西保持红灯
	{
		if(turn_mode==0)			//1100：直行加左转
			light_state=0x98;		//东西红，南北左转+直行
		else if(turn_mode==1)		//1001：只能左转
			light_state=0xC8;		//东西红，南北左转+红
		else						//0100：只能直行
			light_state=0x18;		//东西红，南北直行
	}
	P2=light_state;
}

void display(void) //显示子程序
{		
	buf[1]=sec_nb/10; 		//第1位 东西秒十位
	buf[2]=sec_nb%10; 		//第2位 东西秒个位
	buf[3]=sec_dx/10; 		//第3位 南北秒十位
	buf[0]=sec_dx%10; 		//第4位 南北秒个位		
	P1=0xff;          		// 初始灯为灭的
	P0=0x00;				 ////灭显示
	P1=0xfe;           		//片选LED1
	P0=table[buf[1]];		//送东西时间十位的数码管编码			
	delay(1);				//延时
	P1=0xff;				//关显示
	P0=0x00;				//灭显示
						   
	P1=0xfd;             	//片选LED2
	P0=table[buf[2]];		 //送东西时间个位的数码管编码
	delay(1);				 //延时
	P1=0xff;				//关显示
	P0=0x00;				//关显示
	P1=0Xfb;		  		//片选LED3
	P0=table[buf[3]];		//送南北时间十位的数码管编码
	delay(1);				//延时
	P1=0xff;				 //关显示
	P0=0x00;				 //关显示
	P1=0Xf7;				 //片选LED4	
	P0=table[buf[0]];		//送南北时间个位的数码管编码
	delay(1);				//延时
}

void time0(void) interrupt 1 using 1  	//定时中断子程序
{
    TH0 = 0x3C;
    TL0 = 0xB0;

    countt0++;

	/* 夜间模式：Timer0只负责南北、东西黄灯闪烁 */
	if(yejian==1)
	{
		if(countt0==10)
		{
			Yellow_nb=0;
			Yellow_dx=0;
			light_state=0x00;
		}
		if(countt0>=20)
		{
			countt0=0;
			Yellow_nb=1;
			Yellow_dx=1;
			light_state=0x24;
		}
		return;
	}

    /* 黄灯闪烁：半秒时灭 */
    if(countt0 == 10 && shansuo == 1)
    {
        if(dx_nb == 0)          // 当前东西方向
		{
            Yellow_dx = 0;
			light_state=0x40;
		}
        else                    // 当前南北方向
		{
            Yellow_nb = 0;
			light_state=0x08;
		}
    }

    /* 每1秒执行一次 */
    if(countt0 >= 20)
    {
        countt0 = 0;

        sec_dx--;
        sec_nb--;

        /* 当前是东西方向通行 */
        if(dx_nb == 0)
        {
            /* 东西绿灯时间结束，进入5秒黄灯闪烁 */
            if(sec_dx == 0 && shansuo == 0)
            {
                sec_dx = 5;
                shansuo = 1;

				P2 = 0x00;
				Red_nb = 1;
                Yellow_dx = 1;
				light_state=0x44;
            }

            /* 黄灯闪烁期间，每秒重新点亮 */
            if(shansuo == 1)
			{
                Yellow_dx = 1;
				light_state=0x44;
			}

            /* 黄灯时间结束，切换为南北通行 */
            if(sec_nb == 0)
            {
                P2 = 0x00;

                Green_nb = 1;
                Red_dx = 1;

                dx_nb = 1;
                shansuo = 0;

                sec_nb = set_timenb;
                sec_dx = set_timenb + 5;
				turn_control();
            }
        }

        /* 当前是南北方向通行 */
        else
        {
            /* 南北绿灯时间结束，进入5秒黄灯闪烁 */
            if(sec_nb == 0 && shansuo == 0)
            {
                sec_nb = 5;
                shansuo = 1;

				P2 = 0x00;
				Red_dx = 1;
                Yellow_nb = 1;
				light_state=0x28;
            }

            /* 黄灯闪烁期间，每秒重新点亮 */
            if(shansuo == 1)
			{
                Yellow_nb = 1;
				light_state=0x28;
			}

            /* 黄灯时间结束，切换为东西通行 */
            if(sec_dx == 0)
            {
                P2 = 0x00;

                Green_dx = 1;
                Red_nb = 1;

                dx_nb = 0;
                shansuo = 0;

                sec_dx = set_timedx;
                sec_nb = set_timedx + 5;
				turn_control();
            }
        }
    }
}
void logo()//开机显示88 灯全亮
{ 
	for(n=0;n<50;n++)	//循环显示----50次
   	{
	    P0=0xFF;  //送形“8”
	    P1=0xfe;	//第一位显示
		delay(1);	//延时
	    P1=0xfd;	//第二位显示
		delay(1);	//延时
		P1=0Xfb;	//第三位显示
		delay(1);	//延时
		P1=0Xf7;	//第四位显示
		delay(1);	//延时
	    P1 = 0xff;	//灭显示
	}
}

void delay(int ms)		//延时子程序
{
	uint j,k;
	for(j=0;j<ms;j++)			//延时ms
	   for(k=0;k<124;k++);		//大约1毫秒的延时
}
