#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 65536

/*将传入的第一个文件写入到第二个文件中，然后修改得到写入的字节数*/
static int copy_stream(FILE *in, FILE *out, unsigned long long *out_bytes)
{
    unsigned char buf[BUF_SIZE];
    size_t n;
    unsigned long long total = 0;
    while ((n = fread(buf, 1, BUF_SIZE, in)) > 0)
    {
        if (fwrite(buf, 1, n, out) != n)
        {
            printf("写入失败");
            system("pause");
            return -2;
        }
        total += n;
    }
    if (ferror(in))
    {
        printf("读取失败");
        system("pause");
        return -1;
    }
    if (out_bytes)
        *out_bytes = total;
    return 0;
}

/*输出传入的第一个字符串，然后从屏幕读取一行长度为size的用户输入的内容到指针buf中，并修改去除行末的\n和\r*/
static void prompt_input(const char *msg, char *buf, size_t size)
{
    printf("%s", msg);
    if (!fgets(buf, (int)size, stdin))
    {
        fprintf(stderr, "读取输入失败\n");
        system("pause");
        exit(1);
    }
    /* 去掉末尾换行 */
    size_t len = strlen(buf);
    if (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[len - 1] = '\0';
}

int main(int argc, char *argv[])
{
    SetConsoleOutputCP(65001);
    char pic_path[1024];
    char zip_path[1024];
    char out_path[1024];

    if (argc == 4)
    {
        strncpy(pic_path, argv[1], sizeof(pic_path) - 1);
        pic_path[sizeof(pic_path) - 1] = '\0';
        strncpy(zip_path, argv[2], sizeof(zip_path) - 1);
        zip_path[sizeof(zip_path) - 1] = '\0';
        strncpy(out_path, argv[3], sizeof(out_path) - 1);
        out_path[sizeof(out_path) - 1] = '\0';
    }
    else
    {
        printf("缺少参数 — 进入交互模式。\n**注意**\n   *若要直接将文件拖入窗口,请确保文件名中不包含空格;否则请手动输入包含空格的完整文件路径*\n");
        prompt_input("请输入图片文件路径(也可以直接将图片文件拖入窗口): ", pic_path, sizeof(pic_path));
        prompt_input("请输入压缩包文件路径(也可以直接将压缩包文件拖入窗口): ", zip_path, sizeof(zip_path));
        prompt_input("请输入输出文件路径(将被创建或覆盖)\n**注意**:\n   1.文件名后缀应与原来的图片文件名后缀一致\n   2.若想要直接在当前位置生成,则直接输入[想创建或覆盖的文件名.图片文件名后缀]即可,否则需要完整路径(或直接拖入另一个同一后缀名的图片文件)\n   3.文件名不应与原图片文件名重复,若需要,可以在生成图种之后自行修改文件名\n请输入输出文件路径(将被创建或覆盖): ", out_path, sizeof(out_path));
    }

    printf("将要拼接:\n  图片: %s\n  压缩包: %s\n  输出: %s\n", pic_path, zip_path, out_path);

    /* 检查输出文件是否存在 */
    FILE *fcheck = fopen(out_path, "rb");
    if (fcheck)
    {
        if (fclose(fcheck) != 0)
        {
            fprintf(stderr, "检查关闭输出文件时发生错误\n");
            return 8;
        }
        printf("输出文件已存在，是否覆盖？(y/n): ");
        int c = getchar();
        while (c == '\n' || c == '\r')
            c = getchar();
        if (c != 'y' && c != 'Y')
        {
            printf("已取消。\n");
            system("pause");
            return 0;
        }
        /* 吃掉剩余行 */
        while (c != '\n' && c != EOF)
            c = getchar();
    }

    printf("正在打开文件...\n");
    FILE *fp_pic = fopen(pic_path, "rb");
    if (!fp_pic)
    {
        perror("打开图片文件失败");
        system("pause");
        return 3;
    }

    FILE *fp_zip = fopen(zip_path, "rb");
    if (!fp_zip)
    {
        perror("打开压缩包文件失败");
        if (fclose(fp_pic) != 0)
            fprintf(stderr, "关闭文件时发生错误\n");
        system("pause");
        return 408;
    }

    /* 获取大小作为提示 */
    unsigned long long pic_size = 0, zip_size = 0;
    if (fseek(fp_pic, 0, SEEK_END) == 0)
    {
        pic_size = ftell(fp_pic);
        rewind(fp_pic);
    }
    if (fseek(fp_zip, 0, SEEK_END) == 0)
    {
        zip_size = ftell(fp_zip);
        rewind(fp_zip);
    }
    printf("图片大小: %llu 字节, 压缩包大小: %llu 字节\n", pic_size, zip_size);

    FILE *fp_out = fopen(out_path, "wb");
    if (!fp_out)
    {
        perror("创建输出文件失败");
        if (fclose(fp_pic) != 0 || fclose(fp_zip) != 0)
            fprintf(stderr, "关闭文件时发生错误\n");
        system("pause");
        return 508;
    }

    printf("开始拼接文件...\n");
    unsigned long long written1 = 0, written2 = 0;
    if (copy_stream(fp_pic, fp_out, &written1) != 0)
    {
        fprintf(stderr, "复制图片内容到输出失败\n");
        if (fclose(fp_pic) != 0 || fclose(fp_zip) != 0 || fclose(fp_out) != 0)
            fprintf(stderr, "关闭文件时发生错误\n");
        system("pause");
        return 608;
    }
    printf("已写入图片 %llu 字节\n", written1);

    if (copy_stream(fp_zip, fp_out, &written2) != 0)
    {
        fprintf(stderr, "复制压缩包内容到输出失败\n");
        if (fclose(fp_pic) != 0 || fclose(fp_zip) != 0 || fclose(fp_out) != 0)
            fprintf(stderr, "关闭文件时发生错误\n");
        system("pause");
        return 708;
    }
    printf("已写入压缩包 %llu 字节\n", written2);

    if (fclose(fp_pic) != 0 || fclose(fp_zip) != 0 || fclose(fp_out) != 0)
    {
        fprintf(stderr, "关闭文件时发生错误\n");
        system("pause");
        return 8;
    }

    printf("拼接完成: %s (总共 %llu 字节)\n", out_path, written1 + written2);
    system("pause");
    return 0;
}