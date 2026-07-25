#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define PNG_DEBUG 3
#define PNGH 8
#include <getopt.h>
#include <math.h>
#include <png.h>

void print_help(const char *prog_name)
{
    printf("Использование: %s [ОПЦИИ] ВХОДНОЙ_ФАЙЛ.png\n\n", prog_name);
    printf("Обязательные режимы (только один):\n");
    printf("  --info     Вывести информацию о PNG-файле\n");
    printf("  --circle   Нарисовать окружность\n");
    printf("  --mirror   Отразить область изображения\n");
    printf("  --copy     Скопировать область изображения\n\n");
    printf("Опции для --circle:\n");
    printf("  --center x.y       Координаты центра окружности\n");
    printf("  --radius n         Радиус окружности (> 0)\n");
    printf("  --thickness n      Толщина линии (> 0)\n");
    printf("  --color r.g.b      Цвет линии (например 255.0.0)\n");
    printf("  --fill             Залить окружность\n");
    printf("  --fill_color r.g.b Цвет заливки (например 0.255.0)\n\n");
    printf("Опции для --mirror и --copy:\n");
    printf("  --left_up x.y      Левый верхний угол области\n");
    printf("  --right_down x.y   Правый нижний угол области\n\n");
    printf("Опции для --mirror:\n");
    printf("  --axis x|y         Ось отражения (y — горизонталь, x — вертикаль)\n\n");
    printf("Опции для --copy:\n");
    printf("  --dest_left_up x.y Левый верхний угол области назначения\n\n");
    printf("Общие опции:\n");
    printf("  -h, --help         Показать эту справку\n");
    printf("  -o, --output       Имя выходного файла (по умолчанию out.png)\n\n");
    printf("Примеры:\n");
    printf("  %s --info image.png\n", prog_name);
    printf("  %s --circle --center 200.150 --radius 80 --thickness 3 "
           "--color 255.0.0 --fill --fill_color 0.255.0 image.png\n",
           prog_name);
    printf("  %s --mirror --axis x --left_up 200.100 --right_down 300.200 image.png\n", prog_name);
    printf("  %s --copy --left_up 0.0 --right_down 100.100 --dest_left_up 300.300 image.png\n", prog_name);
}

typedef struct PNG {
    int width, height;
    png_byte color_type;
    png_byte bit_depth;
    png_structp png_ptr;
    png_infop info_ptr;
    int number_of_passes;
    png_bytep *row_pointers;
    int channels;
} PNG;

typedef enum { MODE_NONE, MODE_INFO, MODE_CIRCLE, MODE_MIRROR, MODE_COPY, MODE_FLIP, MODE_EXPAND, MODE_RHOMB } Mode;

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    int r;
    int g;
    int b;
    int a;
} Color;

typedef struct {
    Mode mode;
    char *input_file;
    char *output_file;

    // circle
    Point center;
    int radius;
    int thickness;
    Color color;
    int fill;
    Color fill_color;

    // mirror
    const char *axis;
    Point left_up;
    Point right_down;

    // copy
    Point dest_left_up;

    //flip
    int square_size;
    const char* orientation;

    //expand
    int width_scale;

    //rhomb
    Point upper_vertex;
    int size;

} Args;

enum Option {
    OPT_INFO = 1000,
    OPT_CIRCLE,
    OPT_MIRROR,
    OPT_COPY,
    OPT_FLIP,
    OPT_EXPAND,
    OPT_RHOMB,
    OPT_CENTER,
    OPT_RADIUS,
    OPT_THICKNESS,
    OPT_COLOR,
    OPT_FILL,
    OPT_FILL_COLOR,
    OPT_LEFT_UP,
    OPT_RIGHT_DOWN,
    OPT_AXIS,
    OPT_DEST_LEFT_UP,
    OPT_SQUARE_SIZE,
    OPT_ORIENTATION,
    OPT_WIDTH_SCALE,
    OPT_SIZE,
    OPT_UPPER_VERTEX,
};

void init_args(Args *args)
{
    args->mode = MODE_NONE;
    args->input_file = NULL;
    args->output_file = "out.png";
    args->center.x = 0;
    args->center.y = 0;
    args->radius = 0;
    args->thickness = 1;
    args->color.r = 255;
    args->color.g = 0;
    args->color.b = 0;
    args->color.a = 255;
    args->fill = 0;
    args->fill_color.r = 0;
    args->fill_color.g = 255;
    args->fill_color.b = 0;
    args->fill_color.a = 255;
    args->axis = "x";
    args->left_up.x = 0;
    args->left_up.y = 0;
    args->right_down.x = 0;
    args->right_down.y = 0;
    args->dest_left_up.x = 0;
    args->dest_left_up.y = 0;
    args->orientation = "horizontal";
    args->square_size = 0;
    args->width_scale = 0;
    args->size = 0;
    args->upper_vertex.x = 0;
    args->upper_vertex.y = 0;

}

int parse_point(char *str, Point *p)
{
    if (sscanf(str, "%d.%d", &p->x, &p->y) != 2)
        return 0;
    if (p->x < 0 || p->y < 0)
        return 0;
    return 1;
}

int parse_color(char *str, Color *c)
{
    c->a = 255;
    return sscanf(str, "%d.%d.%d", &c->r, &c->g, &c->b) == 3;
}

static void handle_mode_flags(int opt, Args *args)
{
    switch (opt) {
        case OPT_INFO:
            args->mode = MODE_INFO;
            break;
        case OPT_CIRCLE:
            args->mode = MODE_CIRCLE;
            break;
        case OPT_MIRROR:
            args->mode = MODE_MIRROR;
            break;
        case OPT_COPY:
            args->mode = MODE_COPY;
            break;
        case OPT_FLIP:
            args->mode = MODE_FLIP;
            break;
        case OPT_EXPAND:
            args->mode = MODE_EXPAND;
            break;
        case OPT_RHOMB:
            args->mode = MODE_RHOMB;
            break;
    }
}

// Возврат: 0 = не наш аргумент, 1 = обработан + есть значение,
// 2 = обработан без значения, -1 = ошибка
static int handle_circle_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {
        case OPT_CENTER: // center
            return parse_point((char *)arg, &args->center);

        case OPT_RADIUS: // radius
            // char *end;
            // long val = strtol(arg, &end, 10);

            // if (*end != '\0') {
            //     printf("Ошибка: '%s' не является целым числом\n", arg);
            //     return -1;
            // }

            // args->radius = (int)val;

            args->radius = atoi(arg);
            return args->radius > 0;

        case OPT_THICKNESS: // thickness
            args->thickness = atoi(arg);
            return args->thickness > 0;

        case OPT_COLOR: // color
            return parse_color((char *)arg, &args->color);

        case OPT_FILL: // fill
            args->fill = 1;
            return 1;

        case OPT_FILL_COLOR: // fill_color
            return parse_color((char *)arg, &args->fill_color);
    }
    return 1;
}

static int handle_rhomb_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {

        case OPT_UPPER_VERTEX:
            return parse_point((char *)arg, &args->upper_vertex);

        case OPT_SIZE: // thickness
            args->size = atoi(arg);
            return args->size > 0;

        case OPT_FILL_COLOR: // fill_color
            return parse_color((char *)arg, &args->fill_color);
    }
    return 1;
}

static int handle_mirror_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {
        case OPT_LEFT_UP:
            return parse_point((char *)arg, &args->left_up);
        case OPT_RIGHT_DOWN:
            return parse_point((char *)arg, &args->right_down);

        case OPT_AXIS:
            args->axis = arg;
            return !strcmp(args->axis, "x") || !strcmp(args->axis, "y");
    }
    return 1;
}

static int handle_copy_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {
        case OPT_LEFT_UP:
            return parse_point((char *)arg, &args->left_up);
        case OPT_RIGHT_DOWN:
            return parse_point((char *)arg, &args->right_down);
        case OPT_DEST_LEFT_UP:
            return parse_point((char *)arg, &args->dest_left_up);
    }
    return 1;
}

static int handle_flip_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {
        case OPT_SQUARE_SIZE:
            args->square_size = atoi(arg);
            return args->square_size > 0;
        case OPT_ORIENTATION:
            args->orientation = arg;
            return !strcmp(args->orientation, "horizontal") || !strcmp(args->orientation, "vertical");
    }
    return 1;
}

static int handle_expand_opts(int opt, const char *arg, Args *args)
{
    switch (opt) {
        case OPT_WIDTH_SCALE:
            args->width_scale = atoi(arg);
            return args->width_scale > 0;
        case OPT_FILL_COLOR:
            return parse_color((char *)arg, &args->fill_color);
    }
    return 1;
}

static int validate_args(const Args *args)
{
    if (!args->input_file) {
        printf("Error: input file missing\n");
        return 0;
    }

    if (args->mode == MODE_MIRROR || args->mode == MODE_COPY) {
        if (args->right_down.x < args->left_up.x || args->right_down.y < args->left_up.y) {
            printf("Error: right_down must be >= left_up\n");
            return 0;
        }
    }

    return 1;
}

int parse_args(int argc, char **argv, Args *args)
{
    init_args(args);

    static struct option long_opts[] = {{"help", no_argument, 0, 'h'},
                                        {"output", required_argument, 0, 'o'},
                                        {"input", required_argument, 0, 'i'},
                                        {"info", no_argument, 0, OPT_INFO},
                                        {"circle", no_argument, 0, OPT_CIRCLE},
                                        {"mirror", no_argument, 0, OPT_MIRROR},
                                        {"copy", no_argument, 0, OPT_COPY},
                                        {"flip_squares", no_argument, 0, OPT_FLIP},
                                        {"expand", no_argument, 0, OPT_EXPAND},
                                        {"square_rhombus", no_argument, 0, OPT_RHOMB},
                                        {"center", required_argument, 0, OPT_CENTER},
                                        {"radius", required_argument, 0, OPT_RADIUS},
                                        {"thickness", required_argument, 0, OPT_THICKNESS},
                                        {"color", required_argument, 0, OPT_COLOR},
                                        {"fill", no_argument, 0, OPT_FILL},
                                        {"fill_color", required_argument, 0, OPT_FILL_COLOR},
                                        {"left_up", required_argument, 0, OPT_LEFT_UP},
                                        {"right_down", required_argument, 0, OPT_RIGHT_DOWN},
                                        {"axis", required_argument, 0, OPT_AXIS},
                                        {"dest_left_up", required_argument, 0, OPT_DEST_LEFT_UP},
                                        {"orientation", required_argument, 0, OPT_ORIENTATION},
                                        {"square_size", required_argument, 0, OPT_SQUARE_SIZE},
                                        {"width_scale", required_argument, 0, OPT_WIDTH_SCALE},
                                        {"upper_vertex", required_argument, 0, OPT_UPPER_VERTEX},
                                        {"size", required_argument, 0, OPT_SIZE},
                                        {0, 0, 0, 0}};

    int opt, idx = 0;

    while ((opt = getopt_long(argc, argv, "ho:i:", long_opts, &idx)) != -1) {
        switch (opt) {
            case 'h':
                print_help(argv[0]);
                return 2;

            case 'o':
                args->output_file = optarg;
                break;

            case 'i':
                args->input_file = optarg;
                break;

            /* режимы */
            case OPT_INFO:
            case OPT_CIRCLE:
            case OPT_MIRROR:
            case OPT_COPY:
            case OPT_FLIP:
            case OPT_EXPAND:
            case OPT_RHOMB:
                handle_mode_flags(opt, args);
                break;

            /* circle options */
            case OPT_CENTER:
            case OPT_RADIUS:
            case OPT_THICKNESS:
            case OPT_COLOR:
            case OPT_FILL:
            case OPT_FILL_COLOR:
                if (!handle_circle_opts(opt, optarg, args)) {
                    return 0;
                }
                break;

            /* mirror options */
            case OPT_LEFT_UP:
            case OPT_RIGHT_DOWN:
            case OPT_AXIS:
                if (!handle_mirror_opts(opt, optarg, args)) {
                    return 0;
                }
                break;

            /* copy options */
            case OPT_DEST_LEFT_UP:
                if (!handle_copy_opts(opt, optarg, args)) {
                    return 0;
                }
                break;
            
            case OPT_ORIENTATION:
            case OPT_SQUARE_SIZE:
                if (!handle_flip_opts(opt, optarg, args)) {
                    return 0;
                }
                break;
            
            case OPT_WIDTH_SCALE:
                if (!handle_expand_opts(opt, optarg, args)) {
                    return 0;
                }
                break;
            case OPT_UPPER_VERTEX:
            case OPT_SIZE:
                if (!handle_rhomb_opts(opt, optarg, args)) {
                    return 0;
                }
                break;
            

            default:
                break;
        }
    }

    if (optind < argc) {
        args->input_file = argv[optind];
    }

    return validate_args(args);
}

void read_png_file(char *file_name, PNG *image)
{
    png_destroy_read_struct(&image->png_ptr, &image->info_ptr, NULL);
    png_byte header[PNGH]; // 8 is the maximum size that can be checked

    /* open file and test for it being a png */
    FILE *fp = fopen(file_name, "rb");
    if (!fp) {
        fprintf(stderr, "read error");
        return;
        // Some error handling: file could not be opened
    }
    fread(header, 1, 8, fp);
    if (png_sig_cmp(header, 0, 8)) {
        fprintf(stderr, "read error");
        fclose(fp);
        return;
        // Some error handling: file is not recognized as a PNG
    }

    /* initialize stuff */

    image->png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);

    if (!image->png_ptr) {
        fprintf(stderr, "read error");
        fclose(fp);
        return;
        // Some error handling: png_create_read_struct failed
    }

    image->info_ptr = png_create_info_struct(image->png_ptr);
    if (!image->info_ptr) {
        fprintf(stderr, "read error");
        fclose(fp);
        return;
        // Some error handling: png_create_info_struct failed
    }

    if (setjmp(png_jmpbuf(image->png_ptr))) {
        fprintf(stderr, "read error");
        fclose(fp);
        return;
        // Some error handling: error during init_io
    }

    png_init_io(image->png_ptr, fp);
    png_set_sig_bytes(image->png_ptr, 8);

    png_read_info(image->png_ptr, image->info_ptr);

    image->width = png_get_image_width(image->png_ptr, image->info_ptr);
    image->height = png_get_image_height(image->png_ptr, image->info_ptr);
    image->color_type = png_get_color_type(image->png_ptr, image->info_ptr);
    image->bit_depth = png_get_bit_depth(image->png_ptr, image->info_ptr);
    image->channels = png_get_channels(image->png_ptr, image->info_ptr);

    image->number_of_passes = png_set_interlace_handling(image->png_ptr);
    png_read_update_info(image->png_ptr, image->info_ptr);

    /* read file */
    if (setjmp(png_jmpbuf(image->png_ptr))) {
        fprintf(stderr, "read error");
        fclose(fp);
        return;
        // Some error handling: error during read_image
    }

    image->row_pointers = (png_bytep *)malloc(sizeof(png_bytep) * image->height);
    for (int y = 0; y < image->height; y++)
        image->row_pointers[y] = (png_byte *)malloc(png_get_rowbytes(image->png_ptr, image->info_ptr));

    png_read_image(image->png_ptr, image->row_pointers);

    fclose(fp);
}

void write_png_file(char *file_name, PNG *image)
{
    FILE *fp = fopen(file_name, "wb");
    if (!fp) {
        fprintf(stderr, "write error");
        return;
    }

    png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    png_init_io(png_ptr, fp);

    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    png_set_IHDR(png_ptr, info_ptr, image->width, image->height, image->bit_depth, image->color_type,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
    png_write_info(png_ptr, info_ptr);

    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    png_write_image(png_ptr, image->row_pointers);

    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "write error");
        fclose(fp);
        return;
    }

    png_write_end(png_ptr, NULL);
    png_destroy_write_struct(&png_ptr, &info_ptr);
    fclose(fp);
    // image->png_ptr и image->info_ptr НЕ трогаем
    // — они принадлежат read-структуре
}

void set_pixel(PNG *image, int x, int y, png_byte r, png_byte g, png_byte b, png_byte a)
{
    if (x < 0 || x >= image->width || y < 0 || y >= image->height)
        return;
    image->row_pointers[y][x * image->channels] = r;
    image->row_pointers[y][x * image->channels + 1] = g;
    image->row_pointers[y][x * image->channels + 2] = b;
    if (image->channels == 4) {
        image->row_pointers[y][x * image->channels + 3] = a;
    }
}

void draw_circle(PNG *img, int cx, int cy, int radius, int thickness, Color border, int fill,
                 Color fill_color)
{
    int outer = radius + thickness / 2;
    int inner = radius - (thickness - 1) / 2;
    if (inner < 0)
        inner = 0;

    for (int y = -outer; y <= outer; y++) {
        int x_outer = (int)sqrt((double)(outer * outer - y * y));
        int x_inner = 0;
        if (inner > 0 && y * y <= inner * inner)
            x_inner = (int)sqrt((double)(inner * inner - y * y));

        if (fill && inner > 0 && y * y <= inner * inner) {
            for (int x = -x_inner; x <= x_inner; x++) {
                set_pixel(img, cx + x, cy + y, fill_color.r, fill_color.g, fill_color.b, fill_color.a);
            }
        }

        for (int x = x_inner; x <= x_outer; x++) {
            set_pixel(img, cx + x, cy + y, border.r, border.g, border.b, border.a);
            set_pixel(img, cx - x, cy + y, border.r, border.g, border.b, border.a);
        }
    }
}

png_bytep get_pixel(PNG *img, int x, int y)
{
    if (x < 0 || x >= img->width || y < 0 || y >= img->height) {
        return NULL;
    }
    return &(img->row_pointers[y][x * img->channels]);
}

void mirror_x(PNG *img, int left, int up, int right, int down)
{
    down -= 1;
    right -= 1;
    int middle = (left + right - 1) / 2;
    for (int y = up; y <= down; ++y) {
        for (int x = left; x <= middle; ++x) {
            int x2 = left + right - x;
            png_bytep p1 = get_pixel(img, x, y);
            png_bytep p2 = get_pixel(img, x2, y);
            if (p1 == NULL || p2 == NULL)
                continue;
            for (int c = 0; c < img->channels; ++c) {
                png_byte tmp = p1[c];
                p1[c] = p2[c];
                p2[c] = tmp;
            }
        }
    }
}

void mirror_y(PNG *img, int left, int up, int right, int down)
{
    down -= 1;
    right -= 1;
    int middle = (down + up - 1) / 2;
    for (int y = up; y <= middle; ++y) {
        int y2 = up + down - y;
        for (int x = left; x <= right; ++x) {
            png_bytep p1 = get_pixel(img, x, y);
            png_bytep p2 = get_pixel(img, x, y2);
            if (p1 == NULL || p2 == NULL)
                continue;
            for (int c = 0; c < img->channels; ++c) {
                png_byte tmp = p1[c];
                p1[c] = p2[c];
                p2[c] = tmp;
            }
        }
    }
}

void flip_vertical(PNG *img, int square_size){
    if(img->width <= img->height){
        for(int y = 0; y<img->height/square_size+1; y++){
            
            int y1_square = y*square_size;
            int y2_square = (y+1)*square_size > img->height ? img->height : (y+1)*square_size;    
            
            for(int x = 0; x<img->width/square_size+1; x++){
                int x1_square = x*square_size;
                int x2_square = (x+1)*square_size > img->width ? img->width : (x+1)*square_size;
                
                if((x + y) % 2 == 0){
                    continue;
                }
                mirror_y(img, x1_square, y1_square, x2_square, y2_square);
            }
        }
    }
    else{
        for(int x = 0; x<img->width/square_size+1; x++){
        int x1_square = x*square_size;
        int x2_square = (x+1)*square_size > img->width ? img->width : (x+1)*square_size;
            
        for(int y = 0; y<img->height/square_size+1; y++){
            if((x + y) % 2 == 0){
                continue;
            }
            int y1_square = y*square_size;
            int y2_square = (y+1)*square_size > img->height ? img->height : (y+1)*square_size;    
        
            mirror_y(img, x1_square, y1_square, x2_square, y2_square);
        }
    }
    }
    
}

void flip_horizontal(PNG *img, int square_size){
    if(img->width <= img->height){
        for(int y = 0; y<img->height/square_size+1; y++){
        int y1_square = y*square_size;
        int y2_square = (y+1)*square_size > img->height ? img->height : (y+1)*square_size;    
        for(int x = 0; x<img->width/square_size+1; x++){
            if((x + y) % 2 == 0){
                continue;
            }
            int x1_square = x*square_size;
            int x2_square = (x+1)*square_size > img->width ? img->width : (x+1)*square_size;
            mirror_x(img, x1_square, y1_square, x2_square, y2_square);
        }
    }
    }else{
        for(int x = 0; x<img->width/square_size+1; x++){
        int x1_square = x*square_size;
        int x2_square = (x+1)*square_size > img->width ? img->width : (x+1)*square_size;
           
        for(int y = 0; y<img->height/square_size+1; y++){
            if((x + y) % 2 == 0){
                continue;
            }
            int y1_square = y*square_size;
            int y2_square = (y+1)*square_size > img->height ? img->height : (y+1)*square_size;    
            mirror_x(img, x1_square, y1_square, x2_square, y2_square);
        }
    }
    }
    
}

void expand(PNG *img, int width_scale, Color fill_color){
    int width = img->width * width_scale;

    png_bytep buffer = malloc((size_t)width*img->height * img->channels);
    png_bytep p1;
    if (buffer == NULL)
        return;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < img->height; ++y) {

            if(x % width_scale == 0){
                if((x/width_scale) % 2 != 0){
                    p1 = get_pixel(img, x / width_scale, img->height - 1 - y);
                }else{
                    p1 = get_pixel(img, x/width_scale, y);
                }
                if (p1 == NULL)
                    continue;
                for (int c = 0; c < img->channels; ++c) {
                    buffer[(y * width + x) * img->channels + c] = p1[c];
                }
            }else{
                buffer[(y * width + x) * img->channels] = fill_color.r;
                buffer[(y * width + x) * img->channels + 1] = fill_color.g;
                buffer[(y * width + x) * img->channels + 2] = fill_color.b;
                if(img->channels == 4){
                    buffer[(y * width + x) * img->channels + 3] = fill_color.a;

                }
            }
            
        }
    }
    for (int y = 0; y < img->height; ++y) {
        free(img->row_pointers[y]);
    }
    free(img->row_pointers);

    // создаём новые row_pointers
    img->row_pointers = malloc(sizeof(png_bytep) * img->height);

    for (int y = 0; y < img->height; ++y) {
        img->row_pointers[y] = malloc(width * img->channels);
        memcpy(
            img->row_pointers[y],
            buffer + y * width * img->channels,
            width * img->channels
        );
    }

    // обновляем ширину
    img->width = width;

    // освобождаем временный buffer
    free(buffer);
}

void copy_area(PNG *img, int left, int up, int right, int down, int dest_left, int dest_up)
{
    if (right < left || down < up)
        return;
    int width = right - left + 1;
    int height = down - up + 1;
    png_bytep buffer = malloc((size_t)width * height * img->channels);

    if (buffer == NULL)
        return;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            png_bytep p1 = get_pixel(img, left + x, up + y);
            if (p1 == NULL)
                continue;
            for (int c = 0; c < img->channels; ++c) {
                buffer[(y * width + x) * img->channels + c] = p1[c];
            }
        }
    }
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            png_bytep p1 = get_pixel(img, dest_left + x, dest_up + y);
            if (p1 == NULL)
                continue;
            for (int c = 0; c < img->channels; ++c) {
                p1[c] = buffer[(y * width + x) * img->channels + c];
            }
        }
    }
    free(buffer);
}

void print_info(PNG *image)
{
    printf("Width:      %d\n", image->width);
    printf("Height:     %d\n", image->height);
    printf("Color type: %d\n", image->color_type);
    printf("Bit depth:  %d\n", image->bit_depth);
    printf("Channels:   %d\n", image->channels);
}

void free_png(PNG *img)
{
    if (img->row_pointers != NULL) {
        for (int y = 0; y < img->height; ++y)
            free(img->row_pointers[y]);
        free(img->row_pointers);
        img->row_pointers = NULL;
    }
    if (img->png_ptr != NULL) {
        png_destroy_read_struct(&img->png_ptr, &img->info_ptr, NULL);
        img->png_ptr = NULL;
        img->info_ptr = NULL;
    }
}

void draw_circle_brezenhem(PNG *img, int cx, int cy, int radius, int thickness, Color border)
{
    int x = 0;
    int y = radius;
    int d = 3 - 2 * radius;

    while (x <= y) {
        for (int t = -thickness; t <= thickness; t++) {
            int r = radius + t;

            // 8 симметричных точек
            set_pixel(img, cx + x, cy + r, border.r, border.g, border.b, border.a);
            set_pixel(img, cx - x, cy + r, border.r, border.g, border.b, border.a);
            set_pixel(img, cx + x, cy - r, border.r, border.g, border.b, border.a);
            set_pixel(img, cx - x, cy - r, border.r, border.g, border.b, border.a);

            set_pixel(img, cx + r, cy + x, border.r, border.g, border.b, border.a);
            set_pixel(img, cx - r, cy + x, border.r, border.g, border.b, border.a);
            set_pixel(img, cx + r, cy - x, border.r, border.g, border.b, border.a);
            set_pixel(img, cx - r, cy - x, border.r, border.g, border.b, border.a);
        }

        if (d < 0) {
            d = d + 4 * x + 6;
        } else {
            d = d + 4 * (x - y) + 10;
            y--;
        }

        x++;
    }
    // if (abs(x - cx) + abs(y - cy) <= diag / 2) {
}

void rhomb(PNG *img, int size, int x, int y, Color fill_color){
    int r = floor(size * sqrt(2) / 2);
    int cx = x;
    int cy = y+r;
    int start_x = x-r;
    int end_x = x+r;
    int start_y = y;
    int end_y = y+r*2;
    for (int px = start_x; px < end_x; ++px) {
        for (int py = start_y; py < end_y; ++py) {
            if (abs(px - cx) + abs(py - cy) <= r){
                set_pixel(img, px, py, fill_color.r,fill_color.g,fill_color.b,fill_color.a);
            }
        }
    }
}


int main(int argc, char **argv)
{
    printf("Course work for option 4.13, created by Anatoliy Dirxen.\n");
    Args args;
    int parse_code = parse_args(argc, argv, &args);
    if (parse_code == 2) {
        return 0;
    }
    if (parse_code == 0) {
        return 42;
    }

    PNG image = {0};

    read_png_file(args.input_file, &image);

    if (image.row_pointers == NULL) {
        fprintf(stderr, "Error: failed to load image '%s'\n", args.input_file);
        return 42;
    }
    switch (args.mode) {
        case MODE_INFO:
            print_info(&image);
            break;

        case MODE_CIRCLE:
            draw_circle(&image, args.center.x, args.center.y, args.radius, args.thickness, args.color,
                        args.fill, args.fill_color);
            write_png_file(args.output_file, &image);
            break;

        case MODE_MIRROR:
            if (!strcmp(args.axis, "y")) {
                mirror_y(&image, args.left_up.x, args.left_up.y, args.right_down.x, args.right_down.y);
            } else {
                mirror_x(&image, args.left_up.x, args.left_up.y, args.right_down.x, args.right_down.y);
            }
            write_png_file(args.output_file, &image);
            break;

        case MODE_COPY:
            copy_area(&image, args.left_up.x, args.left_up.y, args.right_down.x, args.right_down.y,
                      args.dest_left_up.x, args.dest_left_up.y);
            write_png_file(args.output_file, &image);
            break;

        case MODE_FLIP:
            // printf("size:  %d.    orient:  %s\n", args.square_size, args.orientation);
            if (!strcmp(args.orientation, "vertical")) {
                flip_vertical(&image, args.square_size);
            } 
            else {
                flip_horizontal(&image, args.square_size);
            }
            write_png_file(args.output_file, &image);
            break;

        case MODE_EXPAND:
            // printf("size:  %d.    orient:  %s\n", args.square_size, args.orientation);
            expand(&image, args.width_scale, args.fill_color);
            write_png_file(args.output_file, &image);
            break;
        case MODE_RHOMB:
            // printf("size:  %d.    orient:  %s\n", args.square_size, args.orientation);
            print_info(&image);
            rhomb(&image, args.size, args.upper_vertex.x, args.upper_vertex.y, args.fill_color);
            write_png_file(args.output_file, &image);
            break;

        default:
            printf("No operation selected\n");
            break;
    }
    free_png(&image);
    printf("%d", 120 % 500);
    printf("%d", 620 % 500);
    return 0;
}

// компиляция macos
// gcc main.c -o mypaint -lpng

// тест окружность
// ./mypaint --circle --center 200.150 --radius 80 --thickness 3
// --color 255.0.0 --fill input.png --fill_color 0.255.0 input.png

// Отражение области:
//  ./mypaint --mirror --axis x --left_up 200.100 --right_down 300.200 input.png

// Копирование области:
// ./mypaint --copy --left_up 0.0 --right_down 100.100 --dest_left_up 300.300 input.png

// ./mypaint --radius 617 --circle --output ./output.png --thickness 12 --fill --fill_color 125.115.54
