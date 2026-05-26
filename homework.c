//#include "show_bmp.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <linux/input.h>

/*
??????
	1????????????    2?????????????   
	3??????????    4???????????   5???????????   6???????????
	7????????????    8?????????????    9????????????   10???????????
	11???????
*/
 
/*
	????????800*480????bmp????
	??????
		char *pathname???????????????
		int *show_1152000bmp_fd??????????????
	??????????  0
			???  -1
*/
int show_1152000bmp(char *pathname, int *show_1152000bmp_fd)
{
	//1????BMP???????lcd?????
	int fd_bmp = open(pathname,  O_RDWR);
	if(fd_bmp == -1)
	{
		printf("show_1152000bmp(), open bmp fail!\n");
		return -1;
	}
	
	//2?????54?????
	int ret = lseek(fd_bmp, 54, SEEK_SET);
	if(ret == -1)
	{
		printf("show_1152000bmp(), lseek bmp fail!\n");
		return -1;		
	}
	
	//3?????BMP?????lcd?????
	char bmp_buf[800*480*3];
	int lcd_buf[800*480];
	bzero(bmp_buf, 800*480*3);
	bzero(lcd_buf, 800*480);
	
	ret = read(fd_bmp, bmp_buf, 800*480*3);//BMP????????bmp_buf??
	if(ret == -1)
	{
		printf("show_1152000bmp(), read bmp fail!\n");
		return -1;		
	}		

	//4?????????????????
	close(fd_bmp);
	
	//5??800*480??A??????800*480??B????????
	int i;
	for(i=0; i<800*480; i++)
	{
		lcd_buf[i] = bmp_buf[i*3]<<0 | bmp_buf[i*3+1]<<8 | bmp_buf[i*3+2]<<16;
		//lcd_buf[0] = bmp_buf[0]<<0 | bmp_buf[1]<<8 | bmp_buf[2]<<16;
		//lcd_buf[1] = bmp_buf[3]<<0 | bmp_buf[4]<<8 | bmp_buf[5]<<16;
		//lcd_buf[2] = bmp_buf[6]<<0 | bmp_buf[7]<<8 | bmp_buf[8]<<16;
	}
	
	//6??lcd_buf?????DDR2??????????mmap?????LCD?????
/*
	for(i=0; i<800*480; i++)
	{
		*(lcd_mmap+i)=lcd_buf[i];
	}	
*/
	int x, y;
	for(y=0; y<480; y++)//???????????????????
	{
		for(x=0; x<800; x++)
		{
			*(show_1152000bmp_fd+800*(479-y)+x)= lcd_buf[800*y+x];
		}
	}
			
	return 0;
}

/*
	?????????????800*480?????????????????????????bmp??
	??
		char *pathname??????????????
		int lcd_x_coordinates??lcd????x??????
		int lcd_y_coordinates??lcd????y?????????x??y????????????????????????	
		int wide?????????????
		int height?????????????
		int *show_bmp_lcd_mmap??????????????
	??????????  0
			???  -1
	
*/
int show_location_bmp(char *pathname,int lcd_x_coordinates, int lcd_y_coordinates, int wide, int height,int *show_bmp_lcd_mmap) 
{
	int i;
	int ret;
	int x, y;
	
	char bmp_buf[wide*height*3];
	int  new_buf[wide*height];
	bzero(bmp_buf, sizeof(bmp_buf));
	bzero(new_buf, sizeof(new_buf));

	int bmp_fd = open(pathname, O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("show_location_bmp(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd,54,SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		printf("show_location_bmp(), lseek bmp failed\n");		
		return -1;
	}

    int *new_p = show_bmp_lcd_mmap + 800*lcd_y_coordinates + lcd_x_coordinates;//3??????????????
	
	ret = read(bmp_fd, bmp_buf, wide*height*3);//4???????????
	if(ret == -1)
	{
		printf("show_location_bmp(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????
	
	for(i=0; i<wide*height; i++)//6??24bits ? 32bits???????
	{
			new_buf[i] = bmp_buf[i*3]<<0  |  bmp_buf[(i*3)+1]<<8 | bmp_buf[(i*3)+2]<<16;		
	}
	
	for(y=0;y<height;y++)//7????????????????
	{
		for(x=0;x<wide;x++)
		{
			*(new_p+(800*((height-1)-y))+x) = new_buf[wide*y+x];
		}
	}
	
	return 0;		
}

/*
	???????BMP????????????????
	??????
		char *pathname??????????
		int *pic_circular_spread_fd??????????????
	??????????  0
			???  -1	
*/
int pic_circular_spread(char *pathname, int* pic_circular_spread_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname, O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_circular_spread(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_circular_spread(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_circular_spread(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	for(k=0; k<467; k+=3)//8??????????????????????
	{
		for(i=0; i<480; i++)
		{
			for(j=0; j<800; j++)
			{
				if((j-400)*(j-400)+(i-240)*(i-240) <= k*k)
				{
					pic_circular_spread_fd[800*i+j] = mi_buf[800*i+j];					
				}
			}
		}
	} 

	return 0;
}

/*
	???????BMP?????????????????
	??????	
		char *pathname??????????
		int *pic_circular_shrink_fd??????????????
	??????????  0
			???  -1		
*/
int pic_circular_shrink(char *pathname, int* pic_circular_shrink_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_circular_shrink(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_circular_shrink(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_circular_shrink(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8???????????????????????
	for(k=468; k>=0; k-=3)
	{
		for(i=0; i<480; i++)
		{
			for(j=0; j<800; j++)
			{
				if((j-400)*(j-400)+(i-240)*(i-240) >= k*k)
					pic_circular_shrink_fd[800*i+j] = mi_buf[800*i+j];
			}
		}
	}	
		
	return 0;
}

/*
	???????BMP??????????????
	??????
		char *pathname??????????
		int *pic_down_fd??????????????
	??????????  0
			???  -1		
*/
int pic_down(char *pathname, int* pic_down_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_down(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_down(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_down(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8????????????????????
	for(i=0; i<480; i++)
	{
		for(j=0; j<800; j++)
		{
			pic_down_fd[800*i+j] = mi_buf[800*i+j];	
		}
		usleep(1000);
	} 	

	return 0;
}

/*
	???????BMP???????????????
	??????
		char *pathname??????????
		int *pic_up_fd??????????????
	??????????  0
			???  -1
*/
int pic_up(char *pathname, int* pic_up_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_up(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_up(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_up(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8?????????????????????
	for(i=479; i>=0; i--)
	{
		for(j=0; j<800; j++)
		{
			pic_up_fd[800*i+j] = mi_buf[800*i+j];	
		}
		usleep(500);
	} 	
	
	return 0;
}

/*
	???????BMP???????????????
	??????
		char *pathname??????????
		int *pic_left_fd??????????????
	??????????  0
			???  -1	
*/
int pic_left(char *pathname, int* pic_left_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_left(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_left(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_left(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8?????????????????????
	for(j=799; j>=0; j--)
	{
		for(i=0; i<480; i++)
		{
			pic_left_fd[800*i+j] = mi_buf[800*i+j];
		}
		usleep(500);
	} 
	
	return 0;
}

/*
	???????BMP???????????????
	??????
		char *pathname??????????
		int *pic_right_fd??????????????
	??????????  0
			???  -1	
*/
int pic_right(char *pathname, int* pic_right_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_right(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_right(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_right(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8?????????????????????
	for(j=0; j<800; j++)
	{
		for(i=0; i<480; i++)
		{
			pic_right_fd[800*i+j] = mi_buf[800*i+j];
		}
		usleep(500);
	} 
		
	return 0;
}

/*
	???????BMP????????????????
	??????
		char *pathname??????????
		int *pic_transverse_blinds_fd??????????????
	??????????  0
			???  -1		
*/
int pic_transverse_blinds(char *pathname, int* pic_transverse_blinds_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_transverse_blinds(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_transverse_blinds(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_transverse_blinds(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8??????????????????????
	for(j=0; j<800/8; j++)
	{
		for(i=0; i<480; i++)
		{
			for(k=0; k<8; k++)
			{
				pic_transverse_blinds_fd[800*i+j+k*800/8] = mi_buf[800*i+j+k*800/8];
			}
		}
		usleep(500);
	}	 
		
	return 0;
}

/*
	???????BMP?????????????????
	??????
		char *pathname??????????
		int *pic_vertical_blinds_fd??????????????
	??????????  0
			???  -1		
*/
int pic_vertical_blinds(char *pathname, int* pic_vertical_blinds_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_vertical_blinds(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_vertical_blinds(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_vertical_blinds(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}

	//8?????????????????????
	for(i=0; i<480/8; i++)
	{
		for(j=0; j<800; j++)
		{
			for(k=0; k<8; k++)
			{
				pic_vertical_blinds_fd[800*(i+k*480/8)+j] = mi_buf[800*(i+k*480/8)+j];
			}
		}
		usleep(500);
	}		
		
	return 0;
}

/*
	???????BMP????????????????
	??????	
		char *pathname??????????
		int *pic_left_right_coincidence_fd??????????????
	??????????  0
			???  -1		
*/
int pic_left_right_coincidence(char *pathname, int* pic_left_right_coincidence_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_left_right_coincidence(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_left_right_coincidence(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_left_right_coincidence(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}	

	for(block=0;block<10;block++)//8??????????????????????
	{
		for(i=40*block;i<(block+1)*40;i++)//????????
		{
			for(j=0;j<480;j++)
			pic_left_right_coincidence_fd[j*800+i]=mi_buf[j*800+i];
		}
		for(line=799-block*40;line>799-(block+1)*40;line--) //?????????
		{
			for(j=0;j<480;j++)
			pic_left_right_coincidence_fd[j*800+line]=mi_buf[j*800+line];
		}
		usleep(100000);	
	}

	return 0;
}

/*
	???????BMP???????????????
	??????	
		char *pathname??????????
		int *pic_mid_spread_fd??????????????
	??????????  0
			???  -1		
*/
int pic_mid_spread(char *pathname, int *pic_mid_spread_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_mid_spread(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_mid_spread(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_mid_spread(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}	

	//8?????????????????????
	for(i=0; i<800/2; i++)
	{
		for(j=0; j<480; j++)
		{
			pic_mid_spread_fd[800/2+800*j+i] = mi_buf[800/2+800*j+i];
			pic_mid_spread_fd[800/2+800*j-i] = mi_buf[800/2+800*j-i];
		}
		usleep(500);
	}  

	return 0;
}

/*
	???????BMP???????????
	??????		
		char *pathname??????????
		int *pic_oblique_block_fd??????????????
	??????????  0
			???  -1	
*/
int pic_oblique_block(char *pathname, int *pic_oblique_block_fd)
{	
	int ret=0;
	int line=0;
	int block=0;
	int i=0, j=0, k=0;
	int m=0, n=0;
	int bmp_fd=0;
	
	char bmp_buf[480*800*3];
	int mi_buf[480*800];	
	int temp_buf[480*800];	
	bzero(mi_buf,sizeof(mi_buf));
	bzero(bmp_buf,sizeof(bmp_buf));
	bzero(temp_buf,sizeof(temp_buf));

	bmp_fd = open(pathname , O_RDONLY);//1????BMP?????
	if(bmp_fd == -1)
	{
		printf("pic_oblique_block(), open bmp failed\n");
		return -1;
	}

	ret = lseek(bmp_fd, 54 , SEEK_SET);//2??????bmp?????54????
	if(ret == -1)
	{
		perror("pic_oblique_block(), lseek bmp failed\n");		
		return -1;
	}

	ret = read(bmp_fd , bmp_buf , sizeof(bmp_buf)); //4???????????
	if(ret == -1)
	{
		printf("pic_oblique_block(), read bmp failed\n");	
		return -1;
	}
	
	close(bmp_fd);//5???????

	for(i=0, j=0 ; i<800*480 ; i++, j+=3)//6??24bits ? 32bits???????
	{
		temp_buf[i] = bmp_buf[j+2]<<16 | bmp_buf[j+1]<<8 | bmp_buf[j] ;
	}

	for(line=0 ; line <=480 ;line++)//7????????????????
	{
		for(i=0; i<=800 ; i++)
		mi_buf[800*line + i] = temp_buf[ (479-line)*800 + i ];
	}	

	//8?????????????????
	for(k=0; k<=14; k++)
	{
		for(i=0; i<8; i++)
		{
			for(j=0; j<8; j++)
			{
				if(i+j <= k)
				{
					for(m=100*i; m<100*(i+1); m++)
					{
						for(n=60*j; n<60*(j+1); n++)
						{
							pic_oblique_block_fd[n*800+m] = mi_buf[n*800+m];
						}
					}
					usleep(200);
				}
			}
		}
	}

	return 0;
}

/*
	?????????????????????lcd??
	??????	
		int color?????????????RGB?????????????
		int lcd_x_coordinates??lcd?????x??????
		int lcd_y_coordinates??lcd?????y?????????x??y????????????????????????
		int wide??????????????
		int height??????????????????wide??height??????????????????
		int *lcd_mmap??????????????
	??????????  0
			???  -1		
*/
int clear_lcd_screen(int color, int lcd_x_coordinates, int lcd_y_coordinates, int wide, int height,int *lcd_mmap)
{
	int x, y;
	int *new_p = lcd_mmap + 800*lcd_y_coordinates + lcd_x_coordinates;
	for(y=0; y<height; y++)
	{
		for(x=0; x<wide; x++)
		{
			*(new_p+ 800*y+x) = color;
		}
	}
	return 0;	
}

/*
    ???????????????????????????????????????????
    ??????
        char *pic1??????????? (???400*240???)
        char *pic2??????????? (???400*240???)
        char *pic3??????????? (???400*240???)
        char *pic4??????????? (???400*240???)
        int *lcd_mmap??LCD????????????
    ??????????  0
            ???  -1
*/
int show_four_pictures(char *pic1, char *pic2, char *pic3, char *pic4, int *lcd_mmap)
{
    // 1. ??????????????????????
    clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_mmap);

    // 2. ???????????????
    // (0, 0)?????400????240
    if (show_location_bmp(pic1, 0, 0, 400, 240, lcd_mmap) == -1) {
        printf("?????????????\n");
    }
    usleep(200000); // ???200ms????????

    // 3. ????????
    // (400, 0)?????400????240
    if (show_location_bmp(pic2, 400, 0, 400, 240, lcd_mmap) == -1) {
        printf("?????????????\n");
    }
    usleep(200000);

    // 4. ????????
    // (0, 240)?????400????240
    if (show_location_bmp(pic3, 0, 240, 400, 240, lcd_mmap) == -1) {
        printf("?????????????\n");
    }
    usleep(200000);

    // 5. ????????
    // (400, 240)?????400????240
    if (show_location_bmp(pic4, 400, 240, 400, 240, lcd_mmap) == -1) {
        printf("?????????????\n");
    }
    
    return 0;
}

/*
    ??????????????????????????
    ??????	
        int *lcd_mmap??????????????
    ??????????  0
            ???  -1		
*/
int pic_four_grid(int *lcd_mmap)
{
    // 1. ???????????? (??????????????????????)
    clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_mmap);
    usleep(100000); 

    // 2. ???????? 1.bmp
    // (0, 0)?????400????240
    if(show_location_bmp("/IOT/1.bmp", 0, 0, 400, 240, lcd_mmap) == -1)
    {
        printf("??? 1.bmp ???\n");
    }
    usleep(300000); // ???300ms????????

    // 3. ???????? 2.bmp
    // (400, 0)?????400????240
    if(show_location_bmp("/IOT/2.bmp", 400, 0, 400, 240, lcd_mmap) == -1)
    {
        printf("??? 2.bmp ???\n");
    }
    usleep(300000);

    // 4. ???????? 3.bmp
    // (0, 240)?????400????240
    if(show_location_bmp("/IOT/3.bmp", 0, 240, 400, 240, lcd_mmap) == -1)
    {
        printf("??? 3.bmp ???\n");
    }
    usleep(300000);

    // 5. ???????? 4.bmp
    // (400, 240)?????400????240
    if(show_location_bmp("/IOT/4.bmp", 400, 240, 400, 240, lcd_mmap) == -1)
    {
        printf("??? 4.bmp ???\n");
    }
    
    return 0;
}


// 绘制初始菜单界面
void draw_menu(int *lcd_p) {
    // 1. 铺满白色背景
    clear_lcd_screen(0xFFFFFF, 0, 0, 800, 480, lcd_p);
    
    // 2. 绘制上方绿色按钮 (自动播放幻灯片)
    if(show_location_bmp("/IOT/start.bmp", 200, 100, 400, 100, lcd_p) == -1) {
        clear_lcd_screen(0x00FF00, 200, 100, 400, 100, lcd_p);
    }

    // 3. 绘制下方蓝色按钮 (四图同屏)
    if(show_location_bmp("/IOT/blue.bmp", 200, 280, 400, 100, lcd_p) == -1) {
        clear_lcd_screen(0x0000FF, 200, 280, 400, 100, lcd_p);
    }
}

int main()
{
    int lcd_fd = open("/dev/fb0", O_RDWR);
    if(lcd_fd == -1) { printf("LCD error!\n"); return -1; }

    int *lcd_p = (int *)mmap(NULL, 800 * 480 * 4, PROT_READ | PROT_WRITE, MAP_SHARED, lcd_fd, 0);
    if (lcd_p == MAP_FAILED) { close(lcd_fd); return -1; }

    char *pic_list[] = {"/IOT/1.bmp", "/IOT/2.bmp", "/IOT/3.bmp", "/IOT/4.bmp"};
    
    // state = -1: 主菜单 (绿色幻灯片，蓝色四宫格)
    // state = 0: 四图同屏
    // state = 1~4: 单张全屏显示
    // state = 5: 自动播放幻灯片
    int state = -1; 
    
    int touch_fd = open("/dev/input/event0", O_RDONLY);
    if (touch_fd == -1) {
        printf("Touch screen error!\n");
    } else {
        struct input_event ev;
        
        // 初始显示菜单
        draw_menu(lcd_p);

        int start_x = -1, start_y = -1;
        int end_x = -1, end_y = -1;
        int cur_x = -1, cur_y = -1;
        int dx, abs_dx, is_swipe;
        int col, row, idx, step;

        fd_set rfds;
        struct timeval tv;
        int ret;
        int ss_idx = 1; // 幻灯片序号

        while(1) {
            FD_ZERO(&rfds);
            FD_SET(touch_fd, &rfds);

            if (state == 5) {
                // 幻灯片模式，设置2秒界面无操作超时
                tv.tv_sec = 2;
                tv.tv_usec = 0;
                ret = select(touch_fd + 1, &rfds, NULL, NULL, &tv);
            } else {
                // 其他模式，阻塞等待触摸
                ret = select(touch_fd + 1, &rfds, NULL, NULL, NULL);
            }

            if (ret == 0 && state == 5) {
                // 幻灯片超时并且没有任何点击: 自动播放下一张
                ss_idx++;
                if (ss_idx > 4) ss_idx = 1;
                
                clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_p);
                for(step = 10; step <= 240; step+=10) {
                    show_location_bmp(pic_list[ss_idx-1], 200, 120, 400, step, lcd_p);
                    usleep(10000); 
                }
                show_location_bmp(pic_list[ss_idx-1], 200, 120, 400, 240, lcd_p);
                continue; // 重新进入等待判断
            }

            if (ret > 0) {
                read(touch_fd, &ev, sizeof(ev));
                
                // 记录当前XY坐标
                if (ev.type == EV_ABS) {
                    if (ev.code == ABS_X) cur_x = ev.value;
                    if (ev.code == ABS_Y) cur_y = ev.value;
                }
                
                // 触摸按下或抬起
                if (ev.type == EV_KEY && ev.code == 330) {
                    if (ev.value == 1) { 
                        // 按下
                        start_x = cur_x;
                        start_y = cur_y;
                    } 
                    else if (ev.value == 0) { 
                        // 抬起
                        end_x = cur_x;
                        end_y = cur_y;
                        
                        dx = end_x - start_x;
                        abs_dx = dx > 0 ? dx : -dx;
                        is_swipe = (abs_dx > 60);

                        // ============ 菜单状态 ============
                        if (state == -1) {
                            if (!is_swipe && end_x >= 200 && end_x <= 600) {
                                if (end_y >= 100 && end_y <= 200) {
                                    // 点击绿色按钮 -> 自动播放幻灯片
                                    state = 5;
                                    ss_idx = 1;
                                    clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_p);
                                    for(step = 10; step <= 240; step+=10) {
                                        show_location_bmp(pic_list[ss_idx-1], 200, 120, 400, step, lcd_p);
                                        usleep(10000); 
                                    }
                                    show_location_bmp(pic_list[ss_idx-1], 200, 120, 400, 240, lcd_p);
                                } 
                                else if (end_y >= 280 && end_y <= 380) {
                                    // 点击蓝色按钮 -> 四图同屏
                                    state = 0;
                                    pic_four_grid(lcd_p);
                                }
                            }
                        }
                        // ============ 自动播放幻灯片状态 ============
                        else if (state == 5) {
                            // 任意触摸/滑动均打断幻灯片并返回主菜单
                            state = -1;
                            draw_menu(lcd_p);
                        }
                        // ============ 四图同屏状态 ============
                        else if (state == 0) {
                            // 如果在四图同屏下发生滑动 -> 返回主菜单
                            if (is_swipe) {
                                state = -1;
                                draw_menu(lcd_p);
                            }
                            // 点击不同区域放大不同图片 (功能保持完美)
                            else if (end_x > 0 && end_y > 0) {
                                col = (end_x < 400) ? 0 : 1;
                                row = (end_y < 240) ? 0 : 1;
                                idx = row * 2 + col; 
                                
                                state = idx + 1;
                                clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_p);
                                
                                // 拉幕展开特效
                                for(step = 10; step <= 240; step+=10) {
                                    show_location_bmp(pic_list[state-1], 200, 120, 400, step, lcd_p);
                                    usleep(10000); // 10ms
                                }
                                show_location_bmp(pic_list[state-1], 200, 120, 400, 240, lcd_p);
                            }
                        } 
                        // ============ 单图放大状态 ============
                        else {
                            if (is_swipe) {
                                // 滑动切换上一张/下一张
                                if (dx > 60) {
                                    state--;
                                    if (state < 1) state = 4;
                                } else if (dx < -60) {
                                    state++;
                                    if (state > 4) state = 1;
                                }
                                
                                clear_lcd_screen(0x000000, 0, 0, 800, 480, lcd_p);
                                for(step = 10; step <= 240; step+=10) {
                                    show_location_bmp(pic_list[state-1], 200, 120, 400, step, lcd_p);
                                    usleep(10000); 
                                }
                                show_location_bmp(pic_list[state-1], 200, 120, 400, 240, lcd_p);
                            } 
                            else {
                                // 没有滑动 -> 退回四宫格
                                state = 0;
                                pic_four_grid(lcd_p);
                            }
                        }
                    } // 抬起结束
                } // 触摸事件结束
            } // (ret > 0)结束
        } // while结束
        close(touch_fd);
    }

    munmap(lcd_p, 800 * 480 * 4);
    close(lcd_fd);
    return 0;
}



