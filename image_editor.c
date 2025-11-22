// 315CA, Ursescu Sebastian

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <math.h>
#include <ctype.h>
#include <stdbool.h>

#define STRING_MAX_LENGTH 40
#define MAX_BINS 256

typedef enum {
	CMD_LOAD,
	CMD_SELECT,
	CMD_HISTOGRAM,
	CMD_EQUALIZE,
	CMD_ROTATE,
	CMD_CROP,
	CMD_APPLY,
	CMD_SAVE,
	CMD_EXIT,

	NO_COMMAND
} command_t;

typedef enum {
	KRN_EDGE,
	KRN_SHARPEN,
	KRN_BLUR,
	KRN_GAUSSIAN_BLUR,

	NO_KERNEL
} kernel_t;

typedef struct {
	unsigned char R;
	unsigned char G;
	unsigned char B;
} pixel_t;

typedef struct {
	int x;
	int y;
} pair_t;

typedef enum {
	FMT_BLACK_WHITE = 1,
	FMT_GRAYSCALE,
	FMT_COLOR,

	FMT_BLACK_WHITE_BIN,
	FMT_GRAYSCALE_BIN,
	FMT_COLOR_BIN,

	NO_FORMAT
} format_t;

typedef struct {
	format_t format;
	pair_t size;

	unsigned char rgb_value;
	pixel_t **pixels;

	pair_t select_1;
	pair_t select_2;
} image_t;

double min(double x, double y)
{
	if (x < y) {
		return x;
	}
	return y;
}

double max(double x, double y)
{
	if (x > y) {
		return x;
	}
	return y;
}

double clamp(double x, double lower, double upper)
{
	return min(upper, max(x, lower));
}

command_t string_to_commmand(char *str)
{
	// transform a string into an enum for ease of use in main function
	// the checker wanted me to return with minus,
	// so I'm going to return with minus
	if (strcmp(str, "LOAD") == 0) {
		return CMD_LOAD;
	}
	if (strcmp(str, "SELECT") == 0) {
		return CMD_SELECT;
	}
	if (strcmp(str, "HISTOGRAM") == 0) {
		return CMD_HISTOGRAM;
	}
	if (strcmp(str, "EQUALIZE") == 0) {
		return CMD_EQUALIZE;
	}
	if (strcmp(str, "ROTATE") == 0) {
		return CMD_ROTATE;
	}
	if (strcmp(str, "CROP") == 0) {
		return CMD_CROP;
	}
	if (strcmp(str, "APPLY") == 0) {
		return CMD_APPLY;
	}
	if (strcmp(str, "SAVE") == 0) {
		return CMD_SAVE;
	}
	if (strcmp(str, "EXIT") == 0) {
		return CMD_EXIT;
	}
	return NO_COMMAND;
}

format_t string_to_format(char *str)
{
	// unknown type
	if (str[0] != 'P') {
		return NO_FORMAT;
	}
	// get the image type number
	char *str_num = str + 1;
	int value = atoi(str_num);

	// unknown type
	if (value <= 0 || value >= NO_FORMAT) {
		value = NO_FORMAT;
	}
	return value;
}

char *format_to_string(format_t format)
{
	// reverse function of "string_to_format"
	switch (format) {
	case FMT_BLACK_WHITE:
		return "P1";
	case FMT_GRAYSCALE:
		return "P2";
	case FMT_COLOR:
		return "P3";
	case FMT_BLACK_WHITE_BIN:
		return "P4";
	case FMT_GRAYSCALE_BIN:
		return "P5";
	case FMT_COLOR_BIN:
		return "P6";
	default:
		return "NONE";
	}
}

kernel_t string_to_kernel(char *str)
{
	if (strcmp(str, "EDGE") == 0) {
		return KRN_EDGE;
	}
	if (strcmp(str, "SHARPEN") == 0) {
		return KRN_SHARPEN;
	}
	if (strcmp(str, "BLUR") == 0) {
		return KRN_BLUR;
	}
	if (strcmp(str, "GAUSSIAN_BLUR") == 0) {
		return KRN_GAUSSIAN_BLUR;
	}
	return NO_KERNEL;
}

double (*get_kernel_matrix(kernel_t kernel))[3]
{
	// all the kernels available
	double (*matrix)[3] = malloc(3 * sizeof(*matrix));
	double edge[3][3] = {{-1.0f, -1.0f, -1.0f},
						{-1.0f, 8.0f, -1.0f},
						{-1.0f, -1.0f, -1.0f}};
	double sharp[3][3] = {{0.0f, -1.0f, 0.0f},
						{-1.0f, 5.0f, -1.0f},
						{0.0f, -1.0f, 0.0f}};
	double blur[3][3] = {{1.0f / 9.0f, 1.0f / 9.0f, 1.0f / 9.0f},
						{1.0f / 9.0f, 1.0f / 9.0f, 1.0f / 9.0f},
						{1.0f / 9.0f, 1.0f / 9.0f, 1.0f / 9.0f}};
	double gauss[3][3] = {{1.0f / 16.0f, 1.0f / 8.0f, 1.0f / 16.0f},
						{1.0f / 8.0f, 1.0f / 4.0f, 1.0f / 8.0f},
						{1.0f / 16.0f, 1.0f / 8.0f, 1.0f / 16.0f}};
	double nothing[3][3] = {{0.0f, 0.0f, 0.0f},
							{0.0f, 0.0f, 0.0f},
							{0.0f, 0.0f, 0.0f}};

	switch (kernel) {
	case KRN_EDGE:
		memcpy(matrix, edge, sizeof(edge));
		break;
	case KRN_SHARPEN:
		memcpy(matrix, sharp, sizeof(sharp));
		break;
	case KRN_BLUR:
		memcpy(matrix, blur, sizeof(blur));
		break;
	case KRN_GAUSSIAN_BLUR:
		memcpy(matrix, gauss, sizeof(gauss));
		break;
	default:
		memcpy(matrix, nothing, sizeof(nothing));
	}

	return matrix;
}

int split_by_token(char *str, char result[5][STRING_MAX_LENGTH])
{
	// remove trailing newline
	str[strcspn(str, "\r\n")] = 0;

	char *ptr = strtok(str, " ");
	int index = 0;

	while (ptr) {
		strcpy(result[index++], ptr);
		ptr = strtok(NULL, " ");
	}
	return index;
}

pixel_t **alloc_img_matrix(int n, int m)
{
	pixel_t **matrix = (pixel_t **)malloc(sizeof(pixel_t *) * n);

	for (int i = 0; i < n; i++) {
		matrix[i] = (pixel_t *)malloc(sizeof(pixel_t) * m);
	}
	return matrix;
}

void free_matrix(pixel_t **mat, pair_t size)
{
	for (int i = 0; i < size.y; i++) {
		free(mat[i]);
	}
	free(mat);
}

void free_img_matrix(image_t img)
{
	// if image is loaded, free the image
	if (img.format < NO_FORMAT) {
		free_matrix(img.pixels, img.size);
	}
}

void get_frequency(image_t img, int freq[MAX_BINS])
{
	// build the frequency array. Only for non-color images.
	for (int y = 0; y < img.size.y; y++) {
		for (int x = 0; x < img.size.x; x++) {
			freq[img.pixels[y][x].R]++;
		}
	}
}

int sum_of_pixels(int top, int freq[MAX_BINS])
{
	// get the sum of pixels in a frequency array
	int sum = 0;
	for (int i = 0; i <= top; i++) {
		sum += freq[i];
	}
	return sum;
}

void swap_pixels(pixel_t *p1, pixel_t *p2)
{
	// swap two pixels
	pixel_t temp = *p1;
	*p1 = *p2;
	*p2 = temp;
}

void copy_image(pixel_t **target, pixel_t **original, pair_t size)
{
	// copy the original image to target. Must be same size
	for (int y = 0; y < size.y; y++) {
		for (int x = 0; x < size.x; x++) {
			target[y][x] = original[y][x];
		}
	}
}

void load_image(image_t *img, char *file_name)
{
	FILE *input = fopen(file_name, "r");

	// check if file exists
	if (!input) {
		printf("Failed to load %s\n", file_name);
		img->format = NO_FORMAT;
		return;
	}

	char magic[STRING_MAX_LENGTH];
	pair_t size;
	unsigned char max_value;

	free_img_matrix(*img);
	fscanf(input, "%s", magic);

	format_t format = string_to_format(magic);

	// no format, so no image loaded
	if (format == NO_FORMAT) {
		printf("Failed to load %s\n", file_name);
		fclose(input);
		img->format = NO_FORMAT;
		return;
	}

	fscanf(input, "%d%d", &size.x, &size.y);
	img->format = format;
	img->select_1.x = 0;
	img->select_1.y = 0;
	img->select_2 = size;
	img->size = size;

	// check if image has max pixel value
	if (img->format != FMT_BLACK_WHITE && img->format != FMT_BLACK_WHITE_BIN) {
		fscanf(input, "%hhu", &max_value);
		img->rgb_value = max_value;
	}

	// get the position in a file before reading the pixels
	unsigned long position = ftell(input);
	bool is_binary = img->format >= FMT_GRAYSCALE_BIN;

	img->pixels = alloc_img_matrix(size.y, size.x);

	if (is_binary) {
		// the file needs to be open again as binary to read binary pixels
		fclose(input);
		input = fopen(file_name, "rb");
		fseek(input, ++position, SEEK_SET);
	}

	for (int y = 0; y < size.y; y++) {
		for (int x = 0; x < size.x; x++) {
			pixel_t temp;

			if (is_binary) {
				fread(&temp.R, sizeof(char), 1, input);
			} else {
				fscanf(input, "%hhu", &temp.R);
			}
			if (img->format == FMT_COLOR || img->format == FMT_COLOR_BIN) {
				if (is_binary) {
					fread(&temp.G, sizeof(char), 1, input);
					fread(&temp.B, sizeof(char), 1, input);
				} else {
					fscanf(input, "%hhu%hhu", &temp.G, &temp.B);
				}
			} else {
				temp.G = temp.R;
				temp.B = temp.R;
			}
			img->pixels[y][x].R = temp.R;
			img->pixels[y][x].G = temp.G;
			img->pixels[y][x].B = temp.B;
		}
	}
	printf("Loaded %s\n", file_name);
	fclose(input);
}

void selection(bool suppressed, image_t *img, int num, ...)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	va_list valist;
	va_start(valist, num);

	if (num == 0) {
		// CMD_SELECT ALL
		img->select_1.x = 0;
		img->select_1.y = 0;

		img->select_2.x = img->size.x;
		img->select_2.y = img->size.y;

		if (!suppressed) {
			printf("Selected ALL\n");
		}
	} else {
		// get the arguments for selection
		int x1 = va_arg(valist, int);
		int y1 = va_arg(valist, int);
		int x2 = va_arg(valist, int);
		int y2 = va_arg(valist, int);

		if (x1 < 0 || x1 > img->size.x) {
			printf("Invalid set of coordinates\n");
			return;
		}
		if (x2 < 0 || x2 > img->size.x) {
			printf("Invalid set of coordinates\n");
			return;
		}
		if (y1 < 0 || y1 > img->size.y) {
			printf("Invalid set of coordinates\n");
			return;
		}
		if (y2 < 0 || y2 > img->size.y) {
			printf("Invalid set of coordinates\n");
			return;
		}
		if (x1 == x2 || y1 == y2) {
			printf("Invalid set of coordinates\n");
			return;
		}
		img->select_1.x = x1;
		img->select_1.y = y1;

		img->select_2.x = x2;
		img->select_2.y = y2;

		// if x1 > x2
		if (img->select_1.x > img->select_2.x) {
			int temp = img->select_1.x;
			img->select_1.x = img->select_2.x;
			img->select_2.x = temp;

			x1 = x2;
			x2 = temp;
		}
		// if y1 > y2
		if (img->select_1.y > img->select_2.y) {
			int temp = img->select_1.y;
			img->select_1.y = img->select_2.y;
			img->select_2.y = temp;

			y1 = y2;
			y2 = temp;
		}
		if (!suppressed) {
			printf("Selected %d %d %d %d\n", x1, y1, x2, y2);
		}
	}

	va_end(valist);
}

void process_selection(image_t *img, char split_command[5][STRING_MAX_LENGTH])
{
	if (strcmp(split_command[1], "ALL") == 0) {
		selection(0, img, 0);
	} else {
		bool stop = 0;

		// convert string to integers
		int x1 = atoi(split_command[1]);
		int y1 = atoi(split_command[2]);
		int x2 = atoi(split_command[3]);
		int y2 = atoi(split_command[4]);

		for (int i = 1; i <= 4; i++) {
			if (split_command[i][0] == '\0') {
				printf("Invalid command\n");
				stop = 1;
				break;
			}
			bool found_alpha = 0;
			// check if the arguments are pure numeric
			for (unsigned long j = 0; j < strlen(split_command[i]); j++) {
				if (isalpha(split_command[i][j])) {
					printf("Invalid command\n");
					stop = 1;
					found_alpha = 1;
					break;
				}
			}
			if (found_alpha == 1) {
				break;
			}
		}

		if (stop == 0) {
			selection(0, img, 4, x1, y1, x2, y2);
		}
	}
}

void crop(image_t *img)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	// if the entire image is already selected,
	// there is no need to modify anything.
	if (img->select_1.x == 0 && img->select_2.x == img->size.x) {
		if (img->select_1.y == 0 && img->select_2.y == img->size.y) {
			printf("Image cropped\n");
			return;
		}
	}
	int new_size_x = img->select_2.x - img->select_1.x;
	int new_size_y = img->select_2.y - img->select_1.y;

	pixel_t **new_matrix = alloc_img_matrix(new_size_y, new_size_x);

	int index_y = 0;

	for (int y = img->select_1.y; y < img->select_2.y; y++) {
		int index_x = 0;

		for (int x = img->select_1.x; x < img->select_2.x; x++) {
			new_matrix[index_y][index_x++] = img->pixels[y][x];
		}
		index_y++;
	}
	free_img_matrix(*img);
	img->size.x = new_size_x;
	img->size.y = new_size_y;

	// select the entire image, with suppressed output
	selection(1, img, 0);

	img->pixels = new_matrix;
	printf("Image cropped\n");
}

void apply(image_t *img, char *command)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	// check if argument exists
	if (command[0] == '\0') {
		printf("Invalid command\n");
		return;
	}

	kernel_t type = string_to_kernel(command);

	if (type == NO_KERNEL) {
		printf("APPLY parameter invalid\n");
		return;
	}

	// color format, no execution
	if (img->format % FMT_COLOR != 0) {
		printf("Easy, Charlie Chaplin\n");
		return;
	}

	double (*kernel_matrix)[3];

	kernel_matrix = get_kernel_matrix(type);

	pixel_t **new_zone = alloc_img_matrix(img->size.y, img->size.x);

	// since the apply function is called upon a selection,
	// the image is not entirely modified
	copy_image(new_zone, img->pixels, img->size);

	for (int y = img->select_1.y; y < img->select_2.y; y++) {
		for (int x = img->select_1.x; x < img->select_2.x; x++) {
			if (x == 0 || x == img->size.x - 1 ||
				y == 0 || y == img->size.y - 1) {
				continue;
			}
			double sum_r = 0.0;
			double sum_g = 0.0;
			double sum_b = 0.0;

			// apply the kernel to each pixel
			for (int i = -1; i <= 1; i++) {
				for (int j = -1; j <= 1; j++) {
					pixel_t current = img->pixels[y + i][x + j];

					sum_r += current.R * kernel_matrix[i + 1][j + 1];
					sum_g += current.G * kernel_matrix[i + 1][j + 1];
					sum_b += current.B * kernel_matrix[i + 1][j + 1];
				}
			}
			sum_r = clamp(sum_r, 0.0f, img->rgb_value * 1.0f);
			sum_g = clamp(sum_g, 0.0f, img->rgb_value * 1.0f);
			sum_b = clamp(sum_b, 0.0f, img->rgb_value * 1.0f);
			sum_r = round(sum_r);
			sum_g = round(sum_g);
			sum_b = round(sum_b);

			new_zone[y][x].R = sum_r;
			new_zone[y][x].G = sum_g;
			new_zone[y][x].B = sum_b;
		}
	}

	free(kernel_matrix);

	free_img_matrix(*img);
	img->pixels = new_zone;

	printf("APPLY %s done\n", command);
}

void histogram(image_t *img, int stars, int bins)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	if (img->format % FMT_COLOR == 0) {
		printf("Black and white image needed\n");
		return;
	}

	int bin_size = MAX_BINS / bins;
	int frequency[MAX_BINS] = { 0 };

	int *reduced_frequency = (int *)malloc(bins * sizeof(int));

	// make the frequency for all pixel values
	get_frequency(*img, frequency);

	// reduce the frequency to the desired amount of bins
	for (int i = 0; i < bins; i++) {
		int sum = 0;
		for (int j = 0; j < bin_size; j++) {
			sum += frequency[bin_size * i + j];
		}
		reduced_frequency[i] = sum;
	}

	int max_freq = reduced_frequency[0];

	for (int i = 1; i < bins; i++) {
		if (reduced_frequency[i] > max_freq) {
			max_freq = reduced_frequency[i];
		}
	}

	// print the histogram
	for (int i = 0; i < bins; i++) {
		double new_stars = 1.0 * reduced_frequency[i] * stars / max_freq;
		int int_stars = (int)(new_stars);

		printf("%d\t|\t", int_stars);
		for (int star = 0; star < int_stars; star++) {
			printf("*");
		}
		printf("\n");
	}
	free(reduced_frequency);
}

void process_histogram(image_t *img, char split_command[5][STRING_MAX_LENGTH])
{
	// assure that the parameters are valid for the histogram function
	bool stop = 0;
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		stop = 1;
	}
	int x = atoi(split_command[1]);
	int y = atoi(split_command[2]);

	if (stop == 0) {
		for (int i = 1; i <= 4; i++) {
			if (split_command[i][0] == '\0' && i <= 2) {
				printf("Invalid command\n");
				stop = 1;
				break;
			}
			if (split_command[i][0] != '\0' && i > 2) {
				printf("Invalid command\n");
				stop = 1;
				break;
			}
		}
	}

	if (!stop) {
		histogram(img, x, y);
	}
}

void equalize(image_t *img)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	if (img->format % FMT_COLOR == 0) {
		printf("Black and white image needed\n");
		return;
	}
	int frequency[MAX_BINS] = { 0 };
	get_frequency(*img, frequency);

	int area = img->size.x * img->size.y;

	for (int y = 0; y < img->size.y; y++) {
		for (int x = 0; x < img->size.x; x++) {
			double new_pixel;

			unsigned char current = img->pixels[y][x].R;

			new_pixel = 1.0 * 255 / area * sum_of_pixels(current, frequency);

			img->pixels[y][x].R = round(new_pixel);
			img->pixels[y][x].G = round(new_pixel);
			img->pixels[y][x].B = round(new_pixel);
		}
	}
	printf("Equalize done\n");
}

pair_t check_selection(image_t img, pair_t sel1, pair_t sel2)
{
	pair_t result;	// x : rotate all ; y : selection check
	result.x = 1;

	if (sel1.x != 0 || sel1.y != 0 ||
		sel2.x != img.size.x || sel2.y != img.size.y) {
		result.x = 0;
		pair_t sides;

		sides.x = abs(img.select_1.x - img.select_2.x);
		sides.y = abs(img.select_1.y - img.select_2.y);

		if (sides.x != sides.y) {
			printf("The selection must be square\n");
			result.y = 1;
		}
	}
	result.y = 0;
	return result;
}

void rotate(image_t *img, char *angle_str)
{
	int angle = atoi(angle_str);
	if (angle % 90 != 0) {
		printf("Unsupported rotation angle\n");
		return;
	}
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	// convert negative angle to pozitive (e.g. -90 = 270)
	int true_angle = (angle + 360) % 360;
	pair_t size = img->size;
	pair_t sel1 = img->select_1;
	pair_t sel2 = img->select_2;
	pair_t result = check_selection(*img, sel1, sel2);
	bool rotate_all = result.x;

	// check for valid selection
	if (result.y == 1) {
		return;
	}

	pair_t new_size, off, from_pos;
	if (rotate_all) {
		off.x = 0;
		off.y = 0;
		new_size = img->size;
		if (true_angle % 180 != 0) {
			new_size.x = img->size.y;
			new_size.y = img->size.x;
		}
	} else {
		off = sel1;
		new_size.x = sel2.x - sel1.x;
		new_size.y = sel2.y - sel1.y;
		size = new_size;
	}

	pixel_t **new = alloc_img_matrix(new_size.y, new_size.x);

	for (int y = 0; y < new_size.y; y++) {
		for (int x = 0; x < new_size.x; x++) {
			switch (true_angle) {
			case 90:	// First row becomes last collumn
				from_pos.y = size.y - (x - off.y) - 1;
				from_pos.x = y + off.x;
				break;
			case 180:	// First collumn becomes last collumn, mirrored
				from_pos.y = size.y - (y - off.y) - 1;
				from_pos.x = size.x - (x - off.x) - 1;
				break;
			case 270:	// First row becomes first collumn, mirrored
				from_pos.y = x + off.y;
				from_pos.x = size.x - (y - off.x) - 1;
				break;
			default:	// Nothing needs to be done
				printf("Rotated %d\n", angle);
				return;
			}
			new[y][x] = img->pixels[from_pos.y][from_pos.x];
		}
	}

	// rotate the entire image
	if (rotate_all == 1) {
		free_img_matrix(*img);
		img->select_2 = new_size;
		img->size = new_size;
		img->pixels = new;
	} else {
		// rotate the selection
		for (int y = 0; y < new_size.y; y++) {
			for (int x = 0; x < new_size.x; x++) {
				img->pixels[y + sel1.y][x + sel1.x] = new[y][x];
			}
		}
		free_matrix(new, new_size);
	}
	printf("Rotated %d\n", angle);
}

void save(image_t img, char *file_name, bool ascii)
{
	if (img.format == NO_FORMAT) {
		printf("No image loaded\n");
		return;
	}
	char *str_format;
	FILE *output;
	switch (ascii) {
	case 1:
		output = fopen(file_name, "wt");

		if (img.format >= FMT_BLACK_WHITE_BIN) {
			str_format = format_to_string(img.format - 3);
		} else {
			str_format = format_to_string(img.format);
		}

		fprintf(output, "%s\n", str_format);
		fprintf(output, "%d %d\n", img.size.x, img.size.y);

		if (img.format != FMT_BLACK_WHITE &&
			img.format != FMT_BLACK_WHITE_BIN) {
			fprintf(output, "%hhu\n", img.rgb_value);
		}

		for (int y = 0; y < img.size.y; y++) {
			for (int x = 0; x < img.size.x; x++) {
				if (img.format == FMT_COLOR || img.format == FMT_COLOR_BIN) {
					fprintf(output, "%hhu ", img.pixels[y][x].R);
					fprintf(output, "%hhu ", img.pixels[y][x].G);
					fprintf(output, "%hhu ", img.pixels[y][x].B);
				} else {
					fprintf(output, "%hhu ", img.pixels[y][x].R);
				}
			}
			fprintf(output, "\n");
		}
		break;
	default:
		output = fopen(file_name, "wb");

		if (img.format >= FMT_BLACK_WHITE_BIN) {
			str_format = format_to_string(img.format);
		} else {
			str_format = format_to_string(img.format + 3);
		}

		fprintf(output, "%s\n", str_format);
		fprintf(output, "%d %d\n", img.size.x, img.size.y);

		if (img.format != FMT_BLACK_WHITE &&
			img.format != FMT_BLACK_WHITE_BIN) {
			fprintf(output, "%hhu\n", img.rgb_value);
		}

		for (int y = 0; y < img.size.y; y++) {
			for (int x = 0; x < img.size.x; x++) {
				if (img.format == FMT_COLOR || img.format == FMT_COLOR_BIN) {
					fwrite(&img.pixels[y][x].R, sizeof(char), 1, output);
					fwrite(&img.pixels[y][x].G, sizeof(char), 1, output);
					fwrite(&img.pixels[y][x].B, sizeof(char), 1, output);
				} else {
					fwrite(&img.pixels[y][x].R, sizeof(char), 1, output);
				}
			}
		}
		break;
	}
	printf("Saved %s\n", file_name);
	fclose(output);
}

void process_save(image_t img, char split_command[5][STRING_MAX_LENGTH])
{
	bool ascii = 0;

	if (strcmp(split_command[2], "ascii") == 0) {
		ascii = 1;
	}
	save(img, split_command[1], ascii);
}

int process_exit(image_t *img)
{
	if (img->format == NO_FORMAT) {
		printf("No image loaded\n");
	}
	free_img_matrix(*img);
	return 0;
}

int main(void)
{
	image_t current_image;

	current_image.format = NO_FORMAT;

	char command[STRING_MAX_LENGTH];
	char split_command[5][STRING_MAX_LENGTH];

	fgets(command, STRING_MAX_LENGTH, stdin);

	int arg_number = split_by_token(command, split_command);

	if (arg_number > 0) {
		bool running = 1;

		while (running && arg_number > 0) {
			command_t type = string_to_commmand(split_command[0]);

			switch (type) {
			case CMD_LOAD:
				load_image(&current_image, split_command[1]);
				break;
			case CMD_SELECT:
				process_selection(&current_image, split_command);
				break;
			case CMD_HISTOGRAM:
				process_histogram(&current_image, split_command);
				break;
			case CMD_EQUALIZE:
				equalize(&current_image);
				break;
			case CMD_ROTATE:
				rotate(&current_image, split_command[1]);
				break;
			case CMD_CROP:
				crop(&current_image);
				break;
			case CMD_APPLY:
				apply(&current_image, split_command[1]);
				break;
			case CMD_SAVE:
				process_save(current_image, split_command);
				break;
			case CMD_EXIT:
				running = process_exit(&current_image);
				break;
			default:
				printf("Invalid command\n");
				break;
			}

			for (int i = 0; i < 5; i++) {
				split_command[i][0] = '\0';
			}
			fgets(command, STRING_MAX_LENGTH, stdin);
			arg_number = split_by_token(command, split_command);
		}
	}

	return 0;
}
