#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

int main()
{
    //1.打开LCD文件
    int lcd_fd = open("/dev/fb0", O_RDWR);
    if (lcd_fd == -1)
    {
        perror("open lcd error");
        return -1;
    }

    //2.内存映射
    int *FB = (int *)mmap(NULL, 800*480*4, PROT_READ | PROT_WRITE, MAP_SHARED,lcd_fd, 0);

    // 图片路径数组，你可以自行修改这三张图片的实际路径
    char *pic_paths[3] = {"/IOT/2.bmp", "/IOT/3.bmp", "/IOT/4.bmp"};

    // 循环显示 3 张图片
    for (int k = 0; k < 3; k++)
    {
        //3.打开图片文件
        int pic_fd = open(pic_paths[k], O_RDWR);
        if (pic_fd == -1)
        {
            perror("open picture error");
            continue; // 打开失败则跳过该图片
        }

        //4.读取54字节格式头
        char head_buf[54] = {0};
        read(pic_fd, head_buf, 54);

        //5.读取3*800*480字节RGB数据
        char rgb_buf[3*800*480] = {0};
        read(pic_fd, rgb_buf, 3*800*480);

        //6.将RGB数据转换成ARGB数据
        int argb_buf[800*480] = {0}; 
        //第0个像素点   红分量        绿分量             蓝分量              透明分量
        // argb_buf[0] = rgb_buf[0] | rgb_buf[1] << 8 | rgb_buf[2] << 16 | 0x00 << 24;
        // argb_buf[1] = rgb_buf[3] | rgb_buf[4] << 8 | rgb_buf[5] << 16 | 0x00 << 24;
        // argb_buf[2] = rgb_buf[6] | rgb_buf[7] << 8 | rgb_buf[8] << 16 | 0x00 << 24;

        for (int i = 0; i < 800*480; i++)
        {
            argb_buf[i] = rgb_buf[3*i] | rgb_buf[3*i+1] << 8 | rgb_buf[3*i+2] << 16 | 0x00 << 24;
        }

        //7.将ARGB数据进行上下颠倒
        int argb_buf2[800*480] = {0};

        // argb_buf2[0] = argb_buf[479*800];
        // argb_buf2[1] = argb_buf[479*800+1];
        // argb_buf2[2] = argb_buf[479*800+2];
        // 。。。
        // argb_buf2[800] = argb_buf[(479-1)*800];
        // argb_buf2[801] = argb_buf[(479-1)*800+1];
        // argb_buf2[802] = argb_buf[(479-1)*800+2];


        for (int y = 0; y < 480; y++)
        {
            for (int x = 0; x < 800; x++)
            {
                argb_buf2[y*800+x] = argb_buf[(479-y)*800+x];
            }
        }

        //8.将ARGB数据写入LCD内存映射区
        for (int i = 0; i < 800*480; i++)
        {
            FB[i] = argb_buf2[i];
        }

        // 关闭当前图片文件，避免内存泄漏/文件句柄泄漏
        close(pic_fd);

        // 睡眠1秒钟，然后再切换到下一张图片
        sleep(1);
    }

    //9.解除内存映射
    munmap(FB, 800*480*4);

    //10.关闭LCD文件
    close(lcd_fd);

    return 0;
}