#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#ifdef __linux__
#include <termios.h>
#include <pthread.h>
#include <unistd.h>
#endif

#ifdef __WIN32
printf("%s","Windows is not supported. And more likely won't.\n");
exit(0);
#endif

#define DEBUG 0
#define INPUT_BUFFER_SIZE 20
#define RECORD_FILE "record-board.bin"
#define MAX_RECORDS_AMOUNT 9

typedef struct Vector2 {
    int x;
    int y;
} Vector2;

char read_binding();
void start_game();
void append_buffer(char**, size_t*, const char*, const size_t);
void open_settings(const char*);
void save_bindings(const char*);
void set_raw_terminal();
void set_canonical_terminal();
void *read_input(void*);
int vec2_cmp(const Vector2, const Vector2);
Vector2 vec2_sum(const Vector2, const Vector2);
Vector2 generate_food(const Vector2*, const size_t, const Vector2);
void save_record_board(const char*, const int[], const size_t);
int* read_record_board(const char*);
void open_record_board();
int comparator(const void*, const void*);

// TODO: Calculate difference beetwen frames and update only them
char move_up = 'w';
char move_down = 's';
char move_right = 'd';
char move_left = 'a';

struct termios original;
Vector2 v2move;
Vector2 v2move_frame;
pthread_mutex_t v2move_mutex;

int main() {
    const char *menu =
        "----------------\n"
        "Great Snake Game\n"
        "----------------\n"
        "Play\n"
        "Record Board\n"
        "Settings\n"
        "Quit\n"
        "\n"
        "Input: ";

    srand(time(NULL));
    const char *config = "config.txt";
    FILE *f = fopen(config, "r");
    if (f == NULL) {
        save_bindings(config);
    } else {
        fscanf(f, "Move up = %c\nMove down = %c\nMove right = %c\nMove left = %c\n",
                &move_up, &move_down, &move_right, &move_left);
        fclose(f);
    }

    system("clear");
    while (1) {
        printf("%s", menu);
        char buffer[INPUT_BUFFER_SIZE];
        fgets(buffer, INPUT_BUFFER_SIZE, stdin);
        // buffer[strlen(buffer) - 1] = '\0';
        buffer[strcspn(buffer, "\n")] = 0;
        if (!strcmp(buffer, "play") || !strcmp(buffer, "p")) {
            system("clear");
            start_game();
        } else if (!strcmp(buffer, "settings") || !strcmp(buffer, "s")) {
            system("clear");
            open_settings(config);
        } else if (!strcmp(buffer, "quit") || !strcmp(buffer, "q")) {
            system("clear");
            return 0;
        } else if (!strcmp(buffer, "record board") || !strcmp(buffer, "rb")) {
            system("clear");
            open_record_board();
        } else {
            printf("Enter play, settings, record board or quit to proceed\n");
            sleep(1);
            system("clear");
        }
    }
    return 0;
}

void open_settings(const char *config) {
    const char *settings_proto = 
        "----------------\n"
        "Settings\n"
        "----------------\n"
        "Move up = %c\n"
        "Move down = %c\n"
        "Move right = %c\n"
        "Move left = %c\n"
        "Back\n"
        "Quit\n"
        "\n"
        "Input: ";

    while (1) {
        char *settings;
        if (!asprintf(&settings, settings_proto,
                    move_up, move_down, move_right, move_left)) {
            fprintf(stderr, "Error: Cannot init settings\n");
            exit(1);
        }
        printf("%s", settings);
        free(settings);
        char buffer[INPUT_BUFFER_SIZE];
        fgets(buffer, INPUT_BUFFER_SIZE, stdin);
        // buffer[strlen(buffer) - 1] = '\0';
        buffer[strcspn(buffer, "\n")] = 0;
        if (!strcmp(buffer, "move up") || !strcmp(buffer, "mu")) {
            printf("Print new binding\n");
            char res = read_binding();
            if (res == '\0') {
                printf("Enter one key\n");
                sleep(1);
                system("clear");
            } else {
                printf("Added successfully\n");
                move_up = res;
                save_bindings(config);
                sleep(1);
                system("clear");
            }
        } else if (!strcmp(buffer, "move down") || !strcmp(buffer, "md")) {
            printf("Print new binding\n");
            char res = read_binding();
            if (res == '\0') {
                printf("Enter one key\n");
                sleep(1);
                system("clear");
            } else {
                printf("Added successfully\n");
                move_down = res;
                save_bindings(config);
                sleep(1);
                system("clear");
            }
        } else if (!strcmp(buffer, "move right") || !strcmp(buffer, "mr")) {
            printf("Print new binding\n");
            char res = read_binding();
            if (res == '\0') {
                printf("Enter one key\n");
                sleep(1);
                system("clear");
            } else {
                printf("Added successfully\n");
                move_right = res;
                save_bindings(config);
                sleep(1);
                system("clear");
            }
        } else if (!strcmp(buffer, "move left") || !strcmp(buffer, "ml")){
            printf("Print new binding\n");
            char res = read_binding();
            if (res == '\0') {
                printf("Enter one key\n");
                sleep(1);
                system("clear");
            } else {
                printf("Added successfully\n");
                move_left = res;
                save_bindings(config);
                sleep(1);
                system("clear");
            }
        } else if (!strcmp(buffer, "back") || !strcmp(buffer, "b")) {
            system("clear");
            return;
        } else if (!strcmp(buffer, "quit") || !strcmp(buffer, "q")) {
            system("clear");
            exit(0);
        } else {
            printf("Enter move right, move down, move right, move left, back, quit to proceed\n");
            sleep(1);
            system("clear");
        }
    }
}

void save_bindings(const char *config) {
    FILE *f = fopen(config, "w");
        if (f == NULL) {
            fprintf(stderr, "Error: cant write to file %s\n", config);
            exit(1);
        }
        fprintf(f, "Move up = %c\nMove down = %c\nMove right = %c\nMove left = %c\n",
                move_up, move_down, move_right, move_left);
    fclose(f);
}

char read_binding() {
    char buffer[2];
    fgets(buffer, 2, stdin);
    if (strlen(buffer) == 1){
        return buffer[0];
    } else {
        return '\0';
    }
}

int vec2_cmp(const Vector2 a, const Vector2 b) {
    if (a.x == b.x && a.y == b.y)
        return 0;
    return 1;
}

void start_game() {
#if DEBUG
    unsigned long long int frames_calc = 0;
#endif
    const useconds_t wait = 500000;
    const Vector2 field = {40, 20};
    size_t snake_size = 10;
    size_t snake_i = 0;
    Vector2 *snake = malloc(snake_size * sizeof(*snake));
    if (snake == NULL) {
        fprintf(stderr, "Error: Cannot init snake\n");
        exit(1);
    }
    snake[snake_i] = (Vector2){field.x / 2, field.y / 2};
    snake_i += 1;
    set_raw_terminal();
    Vector2 food;
#if DEBUG
    food = (Vector2){25, 10};
#else
    food = generate_food(snake, snake_size, field);
#endif
    const char *str_game_over = "Game over";
    int game_over_pos = 0;
    Vector2 v2_game_over = {field.x / 2 - 4, field.y / 2};

    v2move = (Vector2){1, 0};
    v2move_frame = v2move;
    pthread_mutex_init(&v2move_mutex, NULL);
    pthread_t id_read_input;
    if (pthread_create(&id_read_input, NULL, read_input, NULL)) exit(1);

    write(STDOUT_FILENO, "\x1b[?25l", 6);
    int game_over = 1;
    while(game_over) {
        Vector2 head = snake[0];
        size_t game_screen_b_size = 1;
        char *game_screen_b = malloc(game_screen_b_size);
        game_screen_b[0] = 0;
 
#if DEBUG
        char *debug_str;
        // for (size_t i = 0; i < snake_i; 
        if (!asprintf(&debug_str,
                "Debug: p_x = %d, p_y = %d\n"
                "Debug: frames_calc = %llu\n"
                "Debug: head_coor = %d, %d\n",
                food.x, food.y, frames_calc, head.x, head.y)) {
            fprintf(stderr, "Cannot init debug string");
        }
        append_buffer(&game_screen_b, &game_screen_b_size,
                debug_str, strlen(debug_str));
        free(debug_str);
#endif

        for (size_t i = 1; i < snake_i; ++i) {
            if (!vec2_cmp(head, snake[i])) {
                game_over = 0;
                break;
            }
        }

        if (head.x == 0 || head.x == (field.x - 1) 
                || head.y == 0 || head.y == (field.y - 1)) {
            game_over = 0;
        }

        for (int y = 0; y < field.y; ++y) {
            for (int x = 0; x < field.x; ++x) {
                if (y == 0 && x == 0) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            // "┌", strlen("┌"));
                            "┌", 3);
                    // printf("┌");
                    continue;
                }
                if (y == 0 && x == (field.x - 1)) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            "┐", strlen("┐"));
                    // printf("┐");
                    continue;
                }
                if (y == (field.y - 1) && x == 0) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            "└", strlen("└"));
                    // printf("└");
                    continue;
                }
                if (y == (field.y - 1) && x == (field.x - 1)) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            "┘", strlen("┘"));
                    // printf("┘");
                    continue;
                }
                if (y == 0 || y == (field.y - 1)) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            "─", strlen("─"));
                    // printf("-");
                    continue;
                }
                if (x == 0 || x == (field.x - 1)) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            "│", strlen("│"));
                    // printf("│");
                    continue;
                }

                if (!game_over && vec2_cmp(v2_game_over, (Vector2){x, y})
                        && str_game_over[game_over_pos] != 0) {
                    // printf("%c", str_game_over[game_over_pos]);
                    char *tmp;
                    if (!asprintf(&tmp, "%c", str_game_over[game_over_pos])){
                        fprintf(stderr, "Cannot init game over string");
                        exit(1);
                    }
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            tmp, strlen(tmp));
                    free(tmp);
                    game_over_pos += 1;
                    v2_game_over = vec2_sum(v2_game_over, (Vector2){1, 0});
                    continue;
                }

                int find;
                for (size_t i = 0; i < snake_i; ++i) {
                    find = vec2_cmp(snake[i], (Vector2){x, y});
                    if (!find) {
                        append_buffer(&game_screen_b, &game_screen_b_size,
                                "•", strlen("•"));
                        // printf("•");
                        break;
                    }
                }
                if (!find) {
                    continue;
                }

                if (!vec2_cmp(food, (Vector2){x, y})) {
                    append_buffer(&game_screen_b, &game_screen_b_size,
                            // "*", strlen("*"));
                            "$", strlen("$"));
                    // printf("*");
                    continue;
                }
                append_buffer(&game_screen_b, &game_screen_b_size,
                        " ", strlen(" "));
                // printf(" ");

            }
            append_buffer(&game_screen_b, &game_screen_b_size,
                    "\n", strlen("\n"));
            // printf("\n");
        }
        char *game_labels;
        if (!asprintf(&game_labels, "Score: %zu\n" "Quit - <Ctrl-C>\n", snake_i - 1)){
            fprintf(stderr, "Cannot init game labels");
            exit(1);
        }
        append_buffer(&game_screen_b, &game_screen_b_size,
                game_labels, strlen(game_labels));
        free(game_labels);

        write(STDOUT_FILENO, game_screen_b, game_screen_b_size);
#if DEBUG
        frames_calc += 1;
#endif
        free(game_screen_b);

        Vector2 old_tail = snake[snake_i - 1];
        for (size_t i = snake_i - 1; i > 0; --i) {
            snake[i] = snake[i - 1];
        }
        /* mutex? */
        snake[0] = vec2_sum(snake[0], v2move);
        v2move_frame = v2move;

        if (!vec2_cmp(head, food)) {
            if (snake_i + 1 == snake_size) {
                snake_size *= 2;
                snake = realloc(snake, snake_size * sizeof(*snake));
                if (snake == NULL) exit(1);
            }
            snake[snake_i] = old_tail;
            snake_i += 1;

            food = generate_food(snake, snake_i, field);
        }

        usleep(wait);
        write(STDOUT_FILENO, "\x1b[1J", 4);
        write(STDOUT_FILENO, "\x1b[H", 3);
        // system("clear");
    }
    free(snake);

    int* records = read_record_board(RECORD_FILE);
    size_t records_size = 0;
    int* new_records = NULL;
    if (!(records == NULL)) {
        records_size = records[0];
        new_records = malloc(records_size * sizeof(int));
        for (size_t i = 1; i < records_size + 1; ++i)
            new_records[i - 1] = records[i];
        free(records);
        qsort((void*)new_records, records_size, sizeof(new_records[0]), comparator);
    }
    if (records_size < MAX_RECORDS_AMOUNT) {
        records_size += 1;
        new_records = realloc(new_records, records_size * sizeof(int));
        if (new_records == NULL) exit(1);
    }
    new_records[records_size - 1] = snake_i - 1;
#if DEBUG
    printf("Fisrt item updated records = %d\n", new_records[0]);
#endif
    qsort((void*)new_records, records_size, sizeof(new_records[0]), comparator);
    save_record_board(RECORD_FILE, new_records, records_size);

    sleep(1);
    pthread_cancel(id_read_input);
    pthread_join(id_read_input, NULL);
    pthread_mutex_destroy(&v2move_mutex);
    system("clear");
    write(STDOUT_FILENO, "\x1b[?25h", 6);
    set_canonical_terminal();
    return;
}

int* read_record_board(const char* file_path) {
    FILE* f = fopen(file_path, "rb");
    if (f == NULL)
        return NULL;
    size_t records_size = 0;
    size_t read = fread(&records_size, sizeof(records_size), 1, f);
#if DEBUG
    printf("Readed size = %zu\n", records_size);
#endif
    if (!(read == 1)) {
        fprintf(stderr, "Error: Cannot read size of record board\n");
        fclose(f);
        exit(1);
    }
    int* records = malloc(sizeof(int) * records_size + sizeof(int));
    /* Writing size of array at the start of it xd,
     really need to create struct for dynamic arrays */
    records[0] = records_size;
    read = fread(records + 1, sizeof(int), records_size, f);
#if DEBUG
    printf("First readed item = %d\n"
            "Second readed item = %d\n", *(records + 1), records[2]);
#endif
    fclose(f);
    if (!(read == records_size)) {
        fprintf(stderr, "Error: Cannot read record board\n");
        exit(1);
    }
    return records;
}

void save_record_board(
        const char* file_path,
        const int records[],
        const size_t records_size
        ) {
    FILE* f = fopen(file_path, "wb");
    size_t total_writed = 0;
#if DEBUG
    printf("First save index before save = %d\n", records[0]);
#endif
    size_t writed = fwrite(&records_size, sizeof(records_size), 1, f);
    total_writed += writed;
    writed = fwrite(records, sizeof(int), records_size, f);
    total_writed += writed;
    fclose(f);
    if (!(total_writed == records_size + 1)) {
        fprintf(stderr, "Error: Cannot write record board\n");
        exit(1);
    }
}

void set_raw_terminal() {
    struct termios my_ter;
    tcgetattr(STDIN_FILENO, &original);
    my_ter = original;
    atexit(&set_canonical_terminal);
    my_ter.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &my_ter);
}

void set_canonical_terminal() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
}

Vector2 vec2_sum(const Vector2 a, const Vector2 b) {
    Vector2 res = {a.x + b.x, a.y + b.y};
    return res;
}

Vector2 generate_food(const Vector2 *snake,
        const size_t snake_size,
        const Vector2 field) {
    int success = 1;
    Vector2 res;
    while (success) {
        int f_x = ((rand() % (field.x - 2)) + 1);
        int f_y = ((rand() % (field.y - 2)) + 1);
        res = (Vector2){f_x, f_y};
        for (size_t i = 0; i < snake_size; ++i) {
            if (!vec2_cmp(res, snake[i])) {
                break;
            }
            success = 0;
        }
    }
    return res;
}

void append_buffer(char **b, size_t *b_s, const char *s, const size_t s_s) {
    size_t new_size = *b_s + s_s;
    *b = realloc(*b, new_size);
    if (*b == NULL) exit(1);
    *b_s = new_size;
    strncat(*b, s, s_s);
    /* dunno this breaks all */
    // *b[new_size - 1] = 0;
}

void *read_input(void*) {
    char c;
    const Vector2 move_up_vec2 = {0, -1};
    const Vector2 move_down_vec2 = {0, 1};
    const Vector2 move_right_vec2 = {1, 0};
    const Vector2 move_left_vec2 = {-1, 0};
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (iscntrl(c)) {
            // printf("%d\n", c);
        } else if (c == move_up
                && vec2_cmp(v2move_frame, move_down_vec2))
                    {
            pthread_mutex_lock(&v2move_mutex);
            v2move = move_up_vec2;
            pthread_mutex_unlock(&v2move_mutex);
        } else if (c == move_down
                && vec2_cmp(v2move_frame, move_up_vec2)) {
            pthread_mutex_lock(&v2move_mutex);
            v2move = move_down_vec2;
            pthread_mutex_unlock(&v2move_mutex);
        } else if (c == move_right
                && vec2_cmp(v2move_frame, move_left_vec2)) {
            pthread_mutex_lock(&v2move_mutex);
            v2move = move_right_vec2;
            pthread_mutex_unlock(&v2move_mutex);
        } else if (c == move_left 
                && vec2_cmp(v2move_frame, move_right_vec2)) {
            pthread_mutex_lock(&v2move_mutex);
            v2move = move_left_vec2;
            pthread_mutex_unlock(&v2move_mutex);
        }
    }
    return NULL;
}

void open_record_board() {
    while (1) {
        char buffer[200] = "\0";
        strcat(buffer, "----------------\n");
        strcat(buffer, "Record Board\n");
        strcat(buffer, "----------------\n");
        int* records = read_record_board(RECORD_FILE);
        if (records == NULL) {
            strcat(buffer, "Record board is empty. Play to fill it.\n");
        } else {
            size_t records_size = records[0];
            for (size_t i = 0; i < records_size; ++i) {
                char* formated;
                asprintf(&formated, "%zu. %d\n", i + 1, records[i + 1]);
                strcat(buffer, formated);
                free(formated);
            }
        }
        strcat(buffer, "\nBack\nQuit\n\nInput: ");
        printf("%s", buffer);

        char input_buffer[INPUT_BUFFER_SIZE];
        fgets(input_buffer, INPUT_BUFFER_SIZE, stdin);
        input_buffer[strcspn(input_buffer, "\n")] = 0;
        if (!strcmp(input_buffer, "back") || !strcmp(input_buffer, "b")) {
            system("clear");
            return;
        } else if (!strcmp(input_buffer, "quit") || !strcmp(input_buffer, "q")) {
            system("clear");
            exit(0);
        } else {
            printf("Enter back or quit to proceed\n");
            sleep(1);
            system("clear");
        }
    }
    return;
}

int comparator(const void* a, const void* b) {
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x < y) return 1;
    if (x > y) return -1;
    return 0;
}
