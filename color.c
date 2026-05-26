#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>


int main(){

    //1.打开1.txt文件
    int fd = open("/dev/fb0",O_RDWR);
    if(fd == -1)
    {
        printf("open file failed\n");
        return -1;

    }

    int color = 0x00ff00; //绿色

    for(int i = 0; i < 800*480; i++)
    {
        ssize_t num = write(fd, &color, 4);
        if(num == -1)
        {
            printf("write file failed\n");
            return -1;
        }
    }

    int ret = close(fd);
    if(ret == -1)
    {
        printf("close file failed\n");
        return -1;
    }

    printf("open file success\n");

    return 0;
}