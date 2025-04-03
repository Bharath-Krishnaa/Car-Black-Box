/*Documentation
 Name         - Bharath D
 Date         - 17/04/22
 Description  - Car black box
*/

#include "pic_specific.h" // all the requiired header files are included
#include "main.h"
#include "clcd.h"
#include "uart.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include "matrix_keypad.h"
#include<string.h>

int i=0, j=0; // declaring the global variables
int var=0,val=0,count=0;
unsigned long int wait;
unsigned char clock_reg[3],key;
unsigned char time[9];
char speed[3];
unsigned short adc_reg_val;

char menu[6][60] = {"View log        ", "Clear log             ", "Clear log           ", "Set Time        ", "Change Password     ", "Download log         "};
char gear[7][20] = {"ON" , "GN" , "GR" , "G1" , "G2" , "G3" , "G4"};
char enter_pass[5];
char store_event[10][30],str[50];

void display_time(void) // this function displays time
{
	clcd_print(time, LINE2(0));
	clcd_print("ON",LINE2(9));
}

void display_speed(void) // this function dispalys speed using potentiometer and ADC
{
	adc_reg_val = read_adc(CHANNEL4)/10;
	speed[0]=adc_reg_val/10 + 48;
	speed[1]=adc_reg_val%10 + 48;
	speed[2]='\0';
	clcd_print(speed,LINE2(14));
}

static void get_time(void) // this function is used to get time from RTC
{
	clock_reg[0] = read_ds1307(HOUR_ADDR);
	clock_reg[1] = read_ds1307(MIN_ADDR);
	clock_reg[2] = read_ds1307(SEC_ADDR);
	if (clock_reg[0] & 0x40)
	{
		time[0] = i + ((clock_reg[0] >> 4) & 0x01);
		time[1] = j + (clock_reg[0] & 0x0F);
	}
	else
	{
		time[0] = '0' + ((clock_reg[0] >> 4) & 0x03);
		time[1] = '0' + (clock_reg[0] & 0x0F);
	}
	time[2] = ':';
	time[3] = '0' + ((clock_reg[1] >> 4) & 0x0F);
	time[4] = '0' + (clock_reg[1] & 0x0F);
	time[5] = ':';
	time[6] = '0' + ((clock_reg[2] >> 4) & 0x0F);
	time[7] = '0' + (clock_reg[2] & 0x0F);
	time[8] = '\0';
}

void init_config(void)
{
	init_clcd();
	init_i2c();
	init_ds1307();
	init_adc();
	init_matrix_keypad();
	init_clcd();
}

void enter_password(void) // this function is used to store the password entered
{
	short int i;
	unsigned char key;

	for(i=0; i<4;)
	{
		key = read_switches(STATE_CHANGE);
		clcd_print(" ENTER PASSWORD ", LINE1(0));
		if(key == 11)
		{
			enter_pass[i] = '0';
			clcd_print("*",LINE2(i+6));
			i++;
		}
		if(key == 12)
		{
			enter_pass[i] = '1';
			clcd_print("*",LINE2(i+6));
			i++;
		}
	}
}

void main(void)
{
	init_config();

	static char stored_password[5] = {'1','1','1','1'}; // this is the initial password hard coded and set
	int num=2;
	unsigned char key,prekey;
	int i;

	while(1)
	{
		get_time();
		clcd_print(" TIME   EVENT SP", LINE1(0));
		display_time(); // display time function is called
		display_speed(); // display speed function is called
		init_uart();

		key=read_switches(STATE_CHANGE);

		if(key == 2 && val<6)
		{
			val++; // this increment is used to increment gear
			char str[16]="";
			strcat(str,time); // string concatination is perfomed to concate two strings
			strcat(str," ");
			strcat(str,gear[val]);
			strcat(str," ");
			strcat(str,speed);
			str[15] = '\0';
			strcat(store_event[var],str);
			if(var != 10)
				var++; // this increment is used to store next event each time when gear is incremented or decremented 
		}
		if(key == 3 && val>0)
		{
			val--; // this decrement is used to decrement gear
			strcat(str,time); // string concatination is performed to concate two strings
			strcat(str," ");
			strcat(str,gear[val]);
			strcat(str," ");
			strcat(str,speed);
			str[15] = '\0';
			strcat(store_event[var],str);
			if(var != 10)
				var++;
		}
		clcd_print(gear[val],LINE2(9));

		if(key == 11)
		{
			while(1)
			{
				CLEAR_DISP_SCREEN;
				enter_password();

				if(strcmp(enter_pass , stored_password) == 0) // comparing enetered password with hard coded password
				{
					clcd_print("PASSWORD SUCCESS", LINE1(0));
					clcd_print("                          ", LINE2(0));
					for(wait=600000; wait--;);
					int flag=0;
					while(1) // this loop is to display menu
					{
						key = read_switches(STATE_CHANGE);
						prekey = read_switches(LEVEL_CHANGE);

						if(key == 12 && flag < 4)
						{
							flag++; // this is to increment menu
						}
						if(key == 11 && flag > 0)
						{
							flag--; // this is to decrement menu
						}

						clcd_print(menu[flag], LINE1(1)); // this is to display menu on clcd
						clcd_print(menu[flag+1], LINE2(1));

						if(prekey == 11 || prekey == 12)
						{
							count++;
							if(count == 2000)
							{
								count=0;
								//clcd_putch(flag+48,LINE1(13));
								//while(1);

								if(flag == 0) // to perform view log
								{
									int event=0,count=0;
									while(1)
									{
										char keys = read_switches(STATE_CHANGE);
										char prekeys = read_switches(LEVEL_CHANGE);

										if(keys == 12 && event < var)
											event++;
										if(keys == 11 && event>0)
											event--;
										clcd_print(store_event[event],LINE2(0));
										if(prekeys == 12)
										{
											count++;
											if(count == 2000)
											{
												count = 0;
												break;
											}
										}
									}
								}
								if(flag == 1) // to perform clear log
								{
									int count=0;
									while(1)
									{
										char pre_key = read_switches(LEVEL_CHANGE);
										CLEAR_DISP_SCREEN;
										clcd_print("Press key 12 for",LINE1(0));
										clcd_print("5sec to clearlog",LINE2(0));
										if(pre_key == 12)
										{
											count++;
											if(count == 2000)
											{
												count = 0;
												CLEAR_DISP_SCREEN;
												clcd_print("Logs are cleared",LINE1(0));
												for(unsigned long long int wait = 1000000; wait--;);
												break;
											}
										}
									}
								}
								if(flag == 2) // to perform set time 
								{
									while(1)
									{
										CLEAR_DISP_SCREEN;
										clcd_print("Enter key select",LINE1(0));
										char key = read_switches(STATE_CHANGE);
										if(key == 4)
										{
											i++;
											display_time();
										}
										if(key == 6)
										{
											clcd_print("SET TIME                  ",LINE1(0));
											write_ds1307(HOUR_ADDR, i);
											break;
										}

										/*if(key == 4)
										{
											i++;
										}
										if(i>9)
										{
											i=0;
											j++;
										}
										if(j==1 && i==2)
											i=0,j=0;*/
									}
								}
								if(flag == 3) // to perform change password
								{
									CLEAR_DISP_SCREEN;
									short int i;
									unsigned char key;
									for(i=0; i<4;)
									{
										key = read_switches(STATE_CHANGE);
										clcd_print(" ENTER PASSWORD ", LINE1(0));
										if(key == 11)
										{
											stored_password[i] = '0';
											clcd_print("*",LINE2(i+6));
											i++;
										}
										if(key == 12)
										{
											stored_password[i] = '1';
											clcd_print("*",LINE2(i+6));
											i++;
										}
									}
									clcd_print("Password change",LINE1(0));
									clcd_print("is successfull ",LINE2(0));
									for(unsigned long long int wait = 2000000; wait--;);
								}
								if(flag == 4) // to perform download log
								{
									for(i=0; i<10; i++)
									{
										puts(store_event[i]); // all logs are downloaded on minicom using UART
										puts("\n\r");
									}
								}
							}
						}

						if(flag == 0)
						{
							clcd_print(">", LINE1(0));
							clcd_print(" ", LINE2(0));
						}
						else if(flag > 0)
						{
							clcd_print(" ", LINE1(0));
							clcd_print(">", LINE2(0));
						}
					}
				}
				else // if wrong password is entered then 3 attempts will be given
				{
					if(num == 2)
					{
						clcd_print("Wrong Password       ", LINE1(0));
						clcd_print("2 attempts left    ", LINE2(0));
					}
					if(num == 1)
					{
						clcd_print("Wrong Password    ", LINE1(0));
						clcd_print("1 attempts left", LINE2(0));
					}
					if(num == 0)
					{
						clcd_print("Wrong Password    ", LINE1(0));
						clcd_print("All attempt over", LINE2(0));
						while(1);
					}
					num--;
					for(unsigned long i=900000;i--;);
					clcd_print("                          ", LINE2(0));
				}
			}
		}
	}
}
