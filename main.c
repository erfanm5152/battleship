#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#define MAX_USER 100
#define MAX_PLAYER 1000
#define NAGHSHE 10
#define MAX_SIZE_KASHTI 5

typedef struct {
    int satr,soton;
}mokhtasat;

typedef struct keshti {
    int size;
    mokhtasat k[MAX_SIZE_KASHTI];
    char khod_kashti[MAX_SIZE_KASHTI];
    struct keshti *next;
}keshti;

typedef struct {
    char user[MAX_USER];
    int seke;
    keshti *head;
    char naghshe[NAGHSHE][NAGHSHE][2];
}player;

typedef struct {
    player bazikon1;
    player bazikon2;
    char tarikh[100];
    char saat[100];
    int nobat;
    int vaziyat_bazi;
}save;




void show11(void);
void print_linked_list(player bazikon);
// Shared game state.
int nobat;
save save_bazi;
player player1;
player player2;
player bot;

static bool interactive_console(void) {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

static void clear_screen(void) {
    if (!interactive_console()) {
        return;
    }
#ifdef _WIN32
    system("cls");
#else
    fputs("\033[2J\033[H", stdout);
    fflush(stdout);
#endif
}

static bool read_line(char *line, size_t capacity) {
    fflush(stdout);
    if (fgets(line, capacity, stdin) == NULL) {
        exit(ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS);
    }

    size_t length = strcspn(line, "\r\n");
    if (line[length] != '\0') {
        line[length] = '\0';
        return true;
    }

    int next = getchar();
    if (next == '\n' || next == EOF) {
        return true;
    }
    while (next != '\n' && next != EOF) {
        next = getchar();
    }
    return false;
}

static int read_number(void) {
    char line[64];
    for (;;) {
        if (read_line(line, sizeof(line))) {
            errno = 0;
            char *end;
            long result = strtol(line, &end, 10);
            if (end != line && errno == 0 && result >= INT_MIN && result <= INT_MAX) {
                while (isspace((unsigned char)*end)) {
                    end++;
                }
                if (*end == '\0') {
                    return (int)result;
                }
            }
        }
        printf("Enter a whole number: ");
    }
}

static void pause_screen(void) {
    if (interactive_console()) {
        char line[16];
        puts("Press Enter to continue...");
        read_line(line, sizeof(line));
    }
}


keshti *create_keshti(int size) {
    keshti *ship = calloc(1, sizeof(*ship));
    if (ship == NULL) {
        perror("Could not allocate a ship");
        exit(EXIT_FAILURE);
    }
    ship->size = size;
    for (int i = 0; i < size; i++) {
        ship->k[i] = (mokhtasat){-1, -1};
        ship->khod_kashti[i] = 'K';
    }
    return ship;
}

static void free_fleet(player *owner) {
    while (owner->head != NULL) {
        keshti *ship = owner->head;
        owner->head = ship->next;
        free(ship);
    }
}

void sakhte_keshtiha(player*bazikon){
    bazikon->head=create_keshti(1);
    keshti *temp;
    keshti *curr=bazikon->head;
    for (int i = 0; i <3 ; i++,curr=curr->next) {
        temp=create_keshti(1);
        curr->next=temp;
    }
    for (int j = 0; j <3 ; j++,curr=curr->next) {
        temp=create_keshti(2);
        curr->next=temp;
    }
    for (int k = 0; k <2 ; k++,curr=curr->next) {
        temp=create_keshti(3);
        curr->next=temp;
    }
    temp=create_keshti(5);
    curr->next=temp;
}// Builds each player's linked fleet.

void print_naghshe(char naghshe[NAGHSHE][NAGHSHE][2],int n){
    printf("\\ ");
    for (int i = 0; i <10 ; i++) {
        printf("%d ",i);
    }
    printf("\n");
    for (int j = 0; j <NAGHSHE ; j++) {
        printf("%d ",j);
        for (int i = 0; i <NAGHSHE ; i++) {
            printf("%c ",naghshe[j][i][n]);
        }
        printf("\n");
    }
}

void create_board(player *bazikon){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            bazikon->naghshe[i][j][0]='-';
            bazikon->naghshe[i][j][1]='-';
        }
    }
}// Initializes an empty board.




static int minimum(int a, int b) {
    return a < b ? a : b;
}

static bool on_board(int row, int column) {
    return row >= 0 && row < NAGHSHE && column >= 0 && column < NAGHSHE;
}

static bool can_place_ship(const player *owner, int start_row, int start_column,
                           int end_row, int end_column, int size) {
    if (!on_board(start_row, start_column) || !on_board(end_row, end_column)) {
        return false;
    }
    int height = abs(end_row - start_row);
    int width = abs(end_column - start_column);
    if ((height != 0 && width != 0) || height + width != size - 1) {
        return false;
    }
    int row = minimum(start_row, end_row);
    int column = minimum(start_column, end_column);
    for (int i = 0; i < size; i++) {
        if (owner->naghshe[row + (height ? i : 0)][column + (width ? i : 0)][0] != '-') {
            return false;
        }
    }
    return true;
}

void gharar_dadan_w_atraf_keshtiha(player*bazikon){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            if (bazikon->naghshe[i][j][0]=='K'){
                for (int k = i-1; k <i+2 ; k++) {
                    for (int l = j-1; l <j+2 ; l++) {
                        if (k<0||k>9||l<0||l>9||bazikon->naghshe[k][l][0]=='K'){ continue;}
                        else{bazikon->naghshe[k][l][0]='W';}
                    }
                }
            }
        }
    }
}



static void place_ship(player *owner, keshti *ship, int start_row, int start_column,
                       int end_row, int end_column) {
    int row = minimum(start_row, end_row);
    int column = minimum(start_column, end_column);
    for (int i = 0; i < ship->size; i++) {
        int r = row + (start_row != end_row ? i : 0);
        int c = column + (start_column != end_column ? i : 0);
        owner->naghshe[r][c][0] = 'K';
        ship->k[i] = (mokhtasat){r, c};
    }
    gharar_dadan_w_atraf_keshtiha(owner);
}

static void place_original_bot_fleet(player *owner) {
    /* Ship endpoints from the original coursework's bot data files. */
    static const int fleet[][4] = {
        {0, 0, 0, 0}, {9, 9, 9, 9}, {9, 0, 9, 0}, {0, 9, 0, 9},
        {5, 5, 6, 5}, {5, 0, 5, 1}, {7, 0, 7, 1},
        {9, 2, 9, 4}, {7, 7, 7, 9}, {3, 3, 7, 3}
    };
    create_board(owner);
    keshti *ship = owner->head;
    for (size_t i = 0; i < sizeof(fleet) / sizeof(fleet[0]); i++, ship = ship->next) {
        place_ship(owner, ship, fleet[i][0], fleet[i][1], fleet[i][2], fleet[i][3]);
    }
}

static void place_ships_automatically(player *owner) {
    for (int layout = 0; layout < 20; layout++) {
        create_board(owner);
        keshti *ship = owner->head;
        for (; ship != NULL; ship = ship->next) {
            bool placed = false;
            for (int attempt = 0; attempt < 400 && !placed; attempt++) {
                int row = rand() % NAGHSHE;
                int column = rand() % NAGHSHE;
                bool horizontal = rand() % 2;
                int end_row = row + (horizontal ? 0 : ship->size - 1);
                int end_column = column + (horizontal ? ship->size - 1 : 0);
                if (can_place_ship(owner, row, column, end_row, end_column, ship->size)) {
                    place_ship(owner, ship, row, column, end_row, end_column);
                    placed = true;
                }
            }
            if (!placed) {
                break;
            }
        }
        if (ship == NULL) {
            return;
        }
    }
    place_original_bot_fleet(owner);
}

void put_ships(player *owner) {
    int choice;
    do {
        show11();
        choice = read_number();
    } while (choice != 1 && choice != 2);
    clear_screen();
    if (choice == 1) {
        place_ships_automatically(owner);
        return;
    }

    for (keshti *ship = owner->head; ship != NULL; ship = ship->next) {
        for (;;) {
            print_naghshe(owner->naghshe, 0);
            printf("Place a ship of length %d:\n", ship->size);
            printf(ship->size == 1 ? "\tRow: " : "\tStart row: ");
            int row = read_number();
            printf(ship->size == 1 ? "\tColumn: " : "\tStart column: ");
            int column = read_number();
            int end_row = row;
            int end_column = column;
            if (ship->size > 1) {
                printf("\tEnd row: ");
                end_row = read_number();
                printf("\tEnd column: ");
                end_column = read_number();
            }
            clear_screen();
            if (can_place_ship(owner, row, column, end_row, end_column, ship->size)) {
                place_ship(owner, ship, row, column, end_row, end_column);
                break;
            }
            puts("A ship cannot be placed there.");
        }
    }
}

void show(void) {
    printf("1. Play with a Friend\n"
           "2. Play with bot\n"
           "3. Load game\n"
           "4. Load last game\n"
           "5. Settings (placeholder)\n"
           "6. Score Board\n"
           "7. Exit\n");
}// Main menu.
void show1(void) {
    printf("Choose a player profile\n"
           "\t1. Choose an existing profile\n"
           "\t2. New profile\n");
}// Profile selection menu.
void show11(void) {
    printf("Place ships\n"
           "\t1. Auto\n"
           "\t2. Manual\n");
}// Ship placement menu.
void show5(void) {
    printf("\t1. ships \n"
           "\t2. map size\n"
           "\t3. theme (bonus)\n");
}// Original settings menu.



static bool available_name(FILE *users, const char *name) {
    if (name[strspn(name, " \t")] == '\0' || strcmp(name, "BOT") == 0) {
        return false;
    }
    rewind(users);
    player record;
    while (fread(&record, sizeof(record), 1, users) == 1) {
        record.user[MAX_USER - 1] = '\0';
        if (strcmp(record.user, name) == 0) {
            return false;
        }
    }
    return true;
}

static player chose_user(FILE *users) {
    for (;;) {
        show1();
        int choice = read_number();
        clear_screen();
        if (choice == 1) {
            rewind(users);
            int i = 1;
            player record;
            printf("  %-30s %s\n", "PLAYER", "POINTS");
            while (fread(&record, sizeof(record), 1, users) == 1) {
                record.user[MAX_USER - 1] = '\0';
                printf("%d)%-30s %d\n", i++, record.user, record.seke);
            }
            if (i == 1) {
                puts("No existing users. Create a new profile first.");
                continue;
            }
            printf("Enter a player number or -1 to go back.\n");
            int selected = read_number();
            if (selected < 1 || selected >= i ||
                fseek(users, (long)(selected - 1) * (long)sizeof(record), SEEK_SET) != 0 ||
                fread(&record, sizeof(record), 1, users) != 1) {
                continue;
            }
            record.user[MAX_USER - 1] = '\0';
            record.head = NULL;
            return record;
        }
        if (choice == 2) {
            printf("New profile: ");
            player record = {0};
            if (!read_line(record.user, sizeof(record.user)) ||
                !available_name(users, record.user)) {
                puts("Choose a non-empty, unique name (up to 99 characters; BOT is reserved).");
                continue;
            }
            if (fseek(users, 0, SEEK_END) != 0 ||
                fwrite(&record, sizeof(record), 1, users) != 1 || fflush(users) != 0) {
                perror("Could not create a user");
                exit(EXIT_FAILURE);
            }
            clear_screen();
            return record;
        }
    }
}

void play_with_friend(FILE*user){
    printf("First player\n");
    player1=chose_user(user);
    create_board(&player1);
    sakhte_keshtiha(&player1);
    put_ships(&player1);
    print_naghshe(player1.naghshe,0);
    printf("Board for %s\n",player1.user);
    pause_screen();
    clear_screen();
    printf("Second player\n");
    lab5:
    player2=chose_user(user);
    if (strcmp(player1.user,player2.user)==0){
        printf("That profile is already in use.\n"
               "Choose another profile.\n");
        goto lab5;
    }
    create_board(&player2);
    sakhte_keshtiha(&player2);
    put_ships(&player2);
    print_naghshe(player2.naghshe,0);
    printf("Board for %s\n",player2.user);
    pause_screen();
    clear_screen();
}// Sets up both players in a local match.

void print_player(player bazikon){// Debug output.
    puts(bazikon.user);
    printf("%d\n",bazikon.seke);
    printf("Your board\n");
    print_naghshe(bazikon.naghshe,0);
    printf("Opponent view\n");
    print_naghshe(bazikon.naghshe,1);
    print_linked_list(bazikon);

}

bool dorost_bodan_khone_entekhabi(player harif,int satr,int soton){
    if (satr>9||satr<0||soton>9||soton<0){return false;}
    if (harif.naghshe[satr][soton][1]=='S' || harif.naghshe[satr][soton][1]=='C'|| harif.naghshe[satr][soton][1]=='W'||harif.naghshe[satr][soton][1]=='x'){return false;}
    return true;
}
void ghara_dadan_W_dar_naghshe_harif(player*harif){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            if (harif->naghshe[i][j][1]=='C'){
                for (int k = i-1; k <i+2 ; k++) {
                    for (int l = j-1; l <j+2 ; l++) {
                        if (k<0||k>9||l<0||l>9||harif->naghshe[k][l][1]=='C'){ continue;}
                        else{harif->naghshe[k][l][1]='W';}
                    }
                }
            }
        }
    }
}

void print_linked_list(player bazikon){
    keshti *curr=bazikon.head;
    int i=1;
    while (curr!=NULL){
        printf("%d) %d ",i,curr->size);
        for (int j = 0; j <curr->size ; j++) {
            printf(" %d %d ! ",curr->k[j].satr,curr->k[j].soton);
        }
        printf("\n");
        i++;
        curr=curr->next;
    }
}/// Debug output.


void gharar_dadan_C_ha(player **harif, player *bazikon) {
    static const int score_by_size[] = {0, 25, 12, 8, 0, 5};
    keshti **next_ship = &(*harif)->head;
    while (*next_ship != NULL) {
        keshti *ship = *next_ship;
        int hits = 0;
        for (int i = 0; i < ship->size; i++) {
            mokhtasat cell = ship->k[i];
            hits += (*harif)->naghshe[cell.satr][cell.soton][1] == 'S';
        }
        if (hits != ship->size) {
            next_ship = &ship->next;
            continue;
        }
        for (int i = 0; i < ship->size; i++) {
            mokhtasat cell = ship->k[i];
            (*harif)->naghshe[cell.satr][cell.soton][1] = 'C';
        }
        bazikon->seke += score_by_size[ship->size];
        *next_ship = ship->next;
        free(ship);
    }
}

bool emal_taghir_dar_khane_entekhab_shode(player*harif ,int satr,int soton){// Returns true when the shot hits a ship.
    if (harif->naghshe[satr][soton][0]=='W'){
        harif->naghshe[satr][soton][1]='W';
        return false;
    }
    if (harif->naghshe[satr][soton][0]=='K'){
        harif->naghshe[satr][soton][1]='S';
        return true;
    }
    harif->naghshe[satr][soton][1]='x';
    return false;
}
int gameloop(player **bazikon1,player **bazikon2){// Plays a local two-player match.
    player **bazikon,**harif;
    int satr,soton;
    bool a;
    while ((*bazikon1)->head!=NULL && (*bazikon2)->head!=NULL) {
        if (nobat % 2 == 0) {
            bazikon = bazikon1;
            harif = bazikon2;
        } else {
            bazikon = bazikon2;
            harif = bazikon1;
        }
        lab6:
        clear_screen();
        printf("Enter -1 for either coordinate to save and return to the menu.\n");
        print_naghshe((*harif)->naghshe,1);
        printf("%s, choose a target.\n",(*bazikon)->user);
        printf("\tRow: ");
        satr = read_number();
        if (satr==-1){return 10;}// Return to the menu with the match in progress.
        printf("\tColumn: ");
        soton = read_number();
        if (soton==-1){return 10;}// Return to the menu with the match in progress.
        if (dorost_bodan_khone_entekhabi(**harif,satr,soton)==false){
            printf("That cell is unavailable.\n"
                   "Choose another cell.\n");
            pause_screen();// Allow time to read the board.
            goto lab6;
        }
        if ((a=emal_taghir_dar_khane_entekhab_shode(*harif,satr,soton)) == false){nobat++;}
        gharar_dadan_C_ha(harif,*bazikon);
        ghara_dadan_W_dar_naghshe_harif(*harif);
        print_naghshe((*harif)->naghshe,1);
        if (a==false){
            clear_screen();
            print_naghshe((*harif)->naghshe,1);
            pause_screen();
        }// Show the board before changing turns.
    }
    clear_screen();
    if ((*bazikon1)->head!=NULL){
        printf("%s wins!\n"
               "Congratulations.\n",(*bazikon1)->user);
        (*bazikon2)->seke=(*bazikon2)->seke/2;
        pause_screen();
        return 1;// The first player won.
    }
    else{
        printf("%s wins!\n"
               "Congratulations.\n",(*bazikon2)->user);
        (*bazikon1)->seke=(*bazikon1)->seke/2;
        pause_screen();
        return 2;// The second player won.
    }
}

mokhtasat entekhab_khane_bot(){
    mokhtasat a;
    a.satr=rand()%NAGHSHE;
    a.soton=rand()%NAGHSHE;
    return a;
}

int game_loop_bot(player**bazikon1,player**bazikon2){
    player **bazikon,**harif;
    bool a;
    clear_screen();
    int satr,soton;
    while ((*bazikon1)->head != NULL && (*bazikon2)->head != NULL) {
        if (nobat % 2 == 0) {
            bazikon = bazikon1;
            harif = bazikon2;
        }
        else {
            bazikon = bazikon2;
            harif = bazikon1;
        }
        if (strcmp((*bazikon)->user,"BOT")==0){
            lab8: ;
            mokhtasat hadaf;
            hadaf=entekhab_khane_bot();
            if (dorost_bodan_khone_entekhabi(**harif,hadaf.satr,hadaf.soton) == false){
                goto lab8;
            }
            if (emal_taghir_dar_khane_entekhab_shode(*harif,hadaf.satr,hadaf.soton) == false){nobat++;}
            gharar_dadan_C_ha(harif,*bazikon);
            ghara_dadan_W_dar_naghshe_harif(*harif);
            clear_screen();
            printf("The bot fired:\n");
            print_naghshe((*harif)->naghshe,1);
            pause_screen();
        }
        else{
            lab9:
            clear_screen();
            printf("Enter -1 for either coordinate to save and return to the menu.\n");
            print_naghshe((*harif)->naghshe,1);
            printf("%s, choose a target.\n",(*bazikon)->user);
            printf("\tRow: ");
            satr = read_number();
            if (satr==-1){return 10;}// Return to the menu with the match in progress.
            printf("\tColumn: ");
            soton = read_number();
            if (soton==-1){return 10;}// Return to the menu with the match in progress.
            if (dorost_bodan_khone_entekhabi(**harif,satr,soton)==false){
                printf("That cell is unavailable.\n"
                       "Choose another cell.\n");
                pause_screen();
                goto lab9;
            }
            if ((a=emal_taghir_dar_khane_entekhab_shode(*harif,satr,soton)) == false){nobat++;}
            gharar_dadan_C_ha(harif,*bazikon);
            ghara_dadan_W_dar_naghshe_harif(*harif);
            print_naghshe((*harif)->naghshe,1);
            if (a==false){
                clear_screen();
                print_naghshe((*harif)->naghshe,1);
                pause_screen();
            }// Show the board before changing turns.
        }
    }
    clear_screen();
    if ((*bazikon1)->head!=NULL){
        printf("%s wins!\n"
               "Congratulations.\n",(*bazikon1)->user);
        (*bazikon2)->seke=(*bazikon2)->seke/2;
        pause_screen();
        return 1;// The first player won.
    }
    else{
        printf("%s wins!\n"
               "Congratulations.\n",(*bazikon2)->user);
        (*bazikon1)->seke=(*bazikon1)->seke/2;
        pause_screen();
        return 2;// The second player won.
    }
}


static void constrain_save_strings(save *match) {
    match->bazikon1.user[MAX_USER - 1] = '\0';
    match->bazikon2.user[MAX_USER - 1] = '\0';
    match->saat[sizeof(match->saat) - 1] = '\0';
    match->tarikh[sizeof(match->tarikh) - 1] = '\0';
}

static void print_game_list(save match) {
    constrain_save_strings(&match);
    printf("Players: %s and %s\tSaved at %s on %s\n",
           match.bazikon1.user, match.bazikon2.user, match.saat, match.tarikh);
    if (match.vaziyat_bazi == 10) {
        printf("Next turn: %s.\n",
               match.nobat % 2 == 0 ? match.bazikon1.user : match.bazikon2.user);
    } else {
        printf("Finished. Winner: %s.\n",
               match.vaziyat_bazi == 1 ? match.bazikon1.user : match.bazikon2.user);
    }
}

static int print_save_file(FILE *matches) {
    save record;
    int count = 0;
    rewind(matches);
    while (fread(&record, sizeof(record), 1, matches) == 1) {
        printf("%d) ", ++count);
        print_game_list(record);
    }
    return count;
}

static bool read_saved_game(FILE *matches, int index, save *record) {
    if (index < 1 ||
        fseek(matches, (long)(index - 1) * (long)sizeof(*record), SEEK_SET) != 0 ||
        fread(record, sizeof(*record), 1, matches) != 1 ||
        record->vaziyat_bazi != 10) {
        return false;
    }
    constrain_save_strings(record);
    record->bazikon1.head = NULL;
    record->bazikon2.head = NULL;
    return true;
}

static bool save_linked_list(FILE *file, const player *owner) {
    const keshti separator = {0};
    if (fwrite(&separator, sizeof(separator), 1, file) != 1) {
        return false;
    }
    for (const keshti *ship = owner->head; ship != NULL; ship = ship->next) {
        keshti record = *ship;
        record.next = NULL;
        if (fwrite(&record, sizeof(record), 1, file) != 1) {
            return false;
        }
    }
    return fflush(file) == 0;
}

static bool load_fleet(FILE *file, player *owner, int index) {
    rewind(file);
    keshti record;
    for (int section = 0; section < index;) {
        if (fread(&record, sizeof(record), 1, file) != 1) {
            return false;
        }
        if (record.size == 0) {
            section++;
        }
    }

    keshti **next = &owner->head;
    int ships = 0;
    while (fread(&record, sizeof(record), 1, file) == 1 && record.size != 0) {
        if (record.size < 1 || record.size > MAX_SIZE_KASHTI || ships == 10) {
            free_fleet(owner);
            return false;
        }
        for (int i = 0; i < record.size; i++) {
            mokhtasat cell = record.k[i];
            if (!on_board(cell.satr, cell.soton) ||
                owner->naghshe[cell.satr][cell.soton][0] != 'K') {
                free_fleet(owner);
                return false;
            }
        }
        *next = create_keshti(record.size);
        for (int i = 0; i < record.size; i++) {
            (*next)->k[i] = record.k[i];
        }
        next = &(*next)->next;
        ships++;
    }
    return !ferror(file) && ships > 0;
}

static bool save_kardan(FILE *matches, player first, player second) {
    first.head = NULL;
    second.head = NULL;
    save_bazi.bazikon1 = first;
    save_bazi.bazikon2 = second;
    save_bazi.nobat = nobat;
    time_t now = time(NULL);
    const struct tm *local = localtime(&now);
    strcpy(save_bazi.tarikh, "unknown");
    strcpy(save_bazi.saat, "unknown");
    if (local != NULL) {
        strftime(save_bazi.tarikh, sizeof(save_bazi.tarikh), "%Y-%m-%d", local);
        strftime(save_bazi.saat, sizeof(save_bazi.saat), "%H:%M:%S", local);
    }
    return fwrite(&save_bazi, sizeof(save_bazi), 1, matches) == 1 && fflush(matches) == 0;
}

static bool update_user(FILE *users, const player *owner) {
    rewind(users);
    player record;
    while (fread(&record, sizeof(record), 1, users) == 1) {
        record.user[MAX_USER - 1] = '\0';
        if (strcmp(record.user, owner->user) == 0) {
            record.seke += owner->seke;
            record.head = NULL;
            return fseek(users, -(long)sizeof(record), SEEK_CUR) == 0 &&
                   fwrite(&record, sizeof(record), 1, users) == 1 &&
                   fflush(users) == 0;
        }
    }
    return false;
}

static int compare_scores(const void *left, const void *right) {
    const player *a = left;
    const player *b = right;
    return (b->seke > a->seke) - (b->seke < a->seke);
}

static void score_board(FILE *users) {
    player scores[MAX_PLAYER];
    rewind(users);
    size_t count = fread(scores, sizeof(scores[0]), MAX_PLAYER, users);
    qsort(scores, count, sizeof(scores[0]), compare_scores);
    printf("   %-30s %s\n", "PLAYER", "POINTS");
    for (size_t i = 0; i < count; i++) {
        scores[i].user[MAX_USER - 1] = '\0';
        printf("%d) %-30s %d\n", (int)i + 1, scores[i].user, scores[i].seke);
    }
    printf("\n");
}

static void finish_game(FILE *users, FILE *matches, FILE *completed,
                        FILE *fleet1, FILE *fleet2, player *first, player *second) {
    if (save_bazi.vaziyat_bazi == 10) {
        if (!save_linked_list(fleet1, first) || !save_linked_list(fleet2, second) ||
            !save_kardan(matches, *first, *second)) {
            fputs("Could not save the game. Check the local data files.\n", stderr);
            exit(EXIT_FAILURE);
        }
    } else if (!save_kardan(completed, *first, *second) || !update_user(users, first) ||
               (strcmp(second->user, "BOT") != 0 && !update_user(users, second))) {
        fputs("Could not record the completed game or update the scores.\n", stderr);
        exit(EXIT_FAILURE);
    }
    free_fleet(first);
    free_fleet(second);
}

static void resume_game(FILE *users, FILE *matches, FILE *completed,
                        FILE *fleet1, FILE *fleet2, bool last) {
    int count = print_save_file(matches);
    if (count == 0) {
        puts("No saved games.");
        pause_screen();
        return;
    }

    int index = count;
    if (!last) {
        puts("Enter a saved game number or -1 to go back.");
        index = read_number();
        if (index == -1) {
            return;
        }
    }

    if (index < 1 || index > count || !read_saved_game(matches, index, &save_bazi)) {
        puts("That saved game is unavailable.");
        pause_screen();
        return;
    }
    player first = save_bazi.bazikon1;
    player second = save_bazi.bazikon2;
    if (!load_fleet(fleet1, &first, index) || !load_fleet(fleet2, &second, index)) {
        free_fleet(&first);
        free_fleet(&second);
        puts("Could not read both fleets from the saved game.");
        pause_screen();
        return;
    }

    nobat = save_bazi.nobat;
    player *player_one = &first;
    player *player_two = &second;
    if (strcmp(second.user, "BOT") == 0) {
        save_bazi.vaziyat_bazi = game_loop_bot(&player_one, &player_two);
    } else {
        save_bazi.vaziyat_bazi = gameloop(&player_one, &player_two);
    }
    finish_game(users, matches, completed, fleet1, fleet2, &first, &second);
}

static FILE *open_data_file(const char *name, const char *mode) {
    FILE *file = fopen(name, mode);
    if (file == NULL && errno == ENOENT && strcmp(mode, "r+b") == 0) {
        file = fopen(name, "w+b");
    }
    if (file == NULL) {
        perror(name);
        exit(EXIT_FAILURE);
    }
    return file;
}

int main(void) {
    srand((unsigned)time(NULL));
    FILE *users = open_data_file("user.bin", "r+b");
    FILE *matches = open_data_file("save.bin", "a+b");
    FILE *completed = open_data_file("save tamam.bin", "a+b");
    FILE *fleet1 = open_data_file("fkeshti1.bin", "a+b");
    FILE *fleet2 = open_data_file("fkeshti2.bin", "a+b");

    int choice;
    do {
        clear_screen();
        show();
        choice = read_number();
        clear_screen();
        switch (choice) {
            case 1: {
                nobat = 0;
                play_with_friend(users);
                player1.seke = 0;
                player2.seke = 0;
                player *first = &player1;
                player *second = &player2;
                save_bazi.vaziyat_bazi = gameloop(&first, &second);
                finish_game(users, matches, completed, fleet1, fleet2, &player1, &player2);
                break;
            }
            case 2: {
                nobat = 0;
                strcpy(bot.user, "BOT");
                bot.seke = 0;
                sakhte_keshtiha(&bot);
                place_original_bot_fleet(&bot);
                player1 = chose_user(users);
                player1.seke = 0;
                create_board(&player1);
                sakhte_keshtiha(&player1);
                put_ships(&player1);
                player *first = &player1;
                player *second = &bot;
                save_bazi.vaziyat_bazi = game_loop_bot(&first, &second);
                finish_game(users, matches, completed, fleet1, fleet2, &player1, &bot);
                break;
            }
            case 3:
            case 4:
                resume_game(users, matches, completed, fleet1, fleet2, choice == 4);
                break;
            case 5:
                show5();
                pause_screen();
                break;
            case 6:
                score_board(users);
                puts("Completed games:");
                print_save_file(completed);
                pause_screen();
                break;
            case 7:
                break;
            default:
                puts("Choose a menu option from 1 to 7.");
                pause_screen();
        }
    } while (choice != 7);

    fclose(fleet2);
    fclose(fleet1);
    fclose(completed);
    fclose(matches);
    fclose(users);
    return EXIT_SUCCESS;
}
