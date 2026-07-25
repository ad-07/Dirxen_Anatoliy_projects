#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int width;
    int height;
    png_byte color_type;
    png_byte bit_depth;
    png_bytep *rows;
} Image;

void error(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(EXIT_FAILURE);
}

void free_image(Image *img)
{
    if (img->rows) {
        for (int y = 0; y < img->height; y++) {
            free(img->rows[y]);
        }
        free(img->rows);
        img->rows = NULL;
    }
}

void read_png(const char *filename, Image *img)
{
    memset(img, 0, sizeof(Image));

    FILE *fp = fopen(filename, "rb");
    if (!fp)
        error("Cannot open input file");

    png_byte header[8];
    fread(header, 1, 8, fp);

    if (png_sig_cmp(header, 0, 8))
        error("File is not a PNG");

    png_structp png_ptr =
        png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr)
        error("png_create_read_struct failed");

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr)
        error("png_create_info_struct failed");

    if (setjmp(png_jmpbuf(png_ptr)))
        error("Error while reading PNG");

    png_init_io(png_ptr, fp);
    png_set_sig_bytes(png_ptr, 8);

    png_read_info(png_ptr, info_ptr);

    img->width = png_get_image_width(png_ptr, info_ptr);
    img->height = png_get_image_height(png_ptr, info_ptr);
    img->color_type = png_get_color_type(png_ptr, info_ptr);
    img->bit_depth = png_get_bit_depth(png_ptr, info_ptr);

    /* Приводим изображение к формату RGBA 8 бит на канал */
    if (img->bit_depth == 16)
        png_set_strip_16(png_ptr);

    if (img->color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png_ptr);

    if (img->color_type == PNG_COLOR_TYPE_GRAY &&
        img->bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png_ptr);

    if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png_ptr);

    if (img->color_type == PNG_COLOR_TYPE_RGB ||
        img->color_type == PNG_COLOR_TYPE_GRAY ||
        img->color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_filler(png_ptr, 0xFF, PNG_FILLER_AFTER);

    if (img->color_type == PNG_COLOR_TYPE_GRAY ||
        img->color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png_ptr);

    png_read_update_info(png_ptr, info_ptr);

    img->rows = malloc(sizeof(png_bytep) * img->height);
    if (!img->rows)
        error("Memory allocation failed");

    int rowbytes = png_get_rowbytes(png_ptr, info_ptr);

    for (int y = 0; y < img->height; y++) {
        img->rows[y] = malloc(rowbytes);
        if (!img->rows[y])
            error("Memory allocation failed");
    }

    png_read_image(png_ptr, img->rows);

    png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
    fclose(fp);
}

void write_png(const char *filename, Image *img)
{
    FILE *fp = fopen(filename, "wb");
    if (!fp)
        error("Cannot open output file");

    png_structp png_ptr =
        png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr)
        error("png_create_write_struct failed");

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr)
        error("png_create_info_struct failed");

    if (setjmp(png_jmpbuf(png_ptr)))
        error("Error while writing PNG");

    png_init_io(png_ptr, fp);

    png_set_IHDR(
        png_ptr,
        info_ptr,
        img->width,
        img->height,
        8,
        PNG_COLOR_TYPE_RGBA,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT,
        PNG_FILTER_TYPE_DEFAULT
    );

    png_write_info(png_ptr, info_ptr);
    png_write_image(png_ptr, img->rows);
    png_write_end(png_ptr, NULL);

    png_destroy_write_struct(&png_ptr, &info_ptr);
    fclose(fp);
}

void create_diff(Image *a, Image *b, Image *diff)
{
    if (a->width != b->width || a->height != b->height)
        error("Images must have the same size");

    diff->width = a->width;
    diff->height = a->height;
    diff->color_type = PNG_COLOR_TYPE_RGBA;
    diff->bit_depth = 8;

    diff->rows = malloc(sizeof(png_bytep) * diff->height);
    if (!diff->rows)
        error("Memory allocation failed");

    int rowbytes = diff->width * 4; 

    for (int y = 0; y < diff->height; y++) {
        diff->rows[y] = malloc(rowbytes);
        if (!diff->rows[y])
            error("Memory allocation failed");

        for (int x = 0; x < diff->width; x++) {
            png_bytep px1 = &(a->rows[y][x * 4]);
            png_bytep px2 = &(b->rows[y][x * 4]);
            png_bytep out = &(diff->rows[y][x * 4]);

            int equal =
                px1[0] == px2[0] && /* R */
                px1[1] == px2[1] && /* G */
                px1[2] == px2[2] && /* B */
                px1[3] == px2[3];   /* A */

            if (equal) {
                out[0] = 0;
                out[1] = 0;
                out[2] = 0;
                out[3] = 255;
            } else {
                out[0] = 255;
                out[1] = 255;
                out[2] = 255;
                out[3] = 255;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s image1.png image2.png\n", argv[0]);
        return EXIT_FAILURE;
    }

    Image img1, img2, diff;

    read_png(argv[1], &img1);
    read_png(argv[2], &img2);

    create_diff(&img1, &img2, &diff);

    write_png("diff.png", &diff);

    free_image(&img1);
    free_image(&img2);
    free_image(&diff);

    printf("Difference mask saved to diff.png\n");

    return EXIT_SUCCESS;
}