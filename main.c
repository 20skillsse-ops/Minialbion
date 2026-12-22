// Mini Albion - jeu solo pour DS/DSi (libnds)
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 16
#define H 12
#define NB_MOBS 5

enum { HERBE, ARBRE, ROCHE, FORGE };
enum { VILLE, FORET, ZONE_ROUGE };

typedef struct { int x, y, pv; } Mob;

static u8 carte[H][W];
static Mob mobs[NB_MOBS];
static int zone = VILLE, px = 7, py = 6;
static int pv = 20, bois = 0, minerai = 0, argent = 0;
static int epee = 0, armure = 0, potions = 1;
static const char *msg = "Bienvenue ! Va a droite.";
static int redessiner = 1;

static int pvMax(void) { return 20 + armure * 10; }

static Mob *mobEn(int x, int y) {
    for (int i = 0; i < NB_MOBS; i++)
        if (mobs[i].pv > 0 && mobs[i].x == x && mobs[i].y == y) return &mobs[i];
    return NULL;
}

static void genererZone(void) {
    memset(carte, HERBE, sizeof(carte));
    memset(mobs, 0, sizeof(mobs));
    if (zone == VILLE) { carte[2][7] = FORGE; return; }
    for (int y = 0; y < H; y++)
        for (int x = 1; x < W - 1; x++) {
            if (y == 6) continue;               // chemin toujours libre
            int r = rand() % 100;
            if (r < 12) carte[y][x] = ARBRE;
            else if (r < (zone == ZONE_ROUGE ? 28 : 19)) carte[y][x] = ROCHE;
        }
    int n = (zone == ZONE_ROUGE) ? NB_MOBS : 2;
    for (int i = 0; i < n; i++) {
        do { mobs[i].x = 5 + rand() % 10; mobs[i].y = rand() % H; }
        while (carte[mobs[i].y][mobs[i].x] != HERBE || mobEn(mobs[i].x, mobs[i].y) != &mobs[i] && mobEn(mobs[i].x, mobs[i].y));
        mobs[i].pv = (zone == ZONE_ROUGE) ? 12 : 6;
    }
}

static void carre(int x, int y, int marge, u16 couleur) {
    for (int j = marge; j < 16 - marge; j++)
        for (int i = marge; i < 16 - marge; i++)
            VRAM_A[(y * 16 + j) * 256 + x * 16 + i] = couleur;
}

static void dessinerCarte(void) {
    u16 sol = zone == VILLE ? RGB15(18,18,16) : zone == FORET ? RGB15(8,20,8) : RGB15(18,6,6);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            carre(x, y, 0, sol);
            if (carte[y][x] == ARBRE) carre(x, y, 2, RGB15(3,11,3));
            if (carte[y][x] == ROCHE) carre(x, y, 3, RGB15(22,22,25));
            if (carte[y][x] == FORGE) carre(x, y, 1, RGB15(31,20,0));
        }
    for (int i = 0; i < NB_MOBS; i++)
        if (mobs[i].pv > 0) carre(mobs[i].x, mobs[i].y, 3, RGB15(20,0,24));
    carre(px, py, 4, RGB15(5,12,31));
}

static void dessinerMenu(void) {
    const char *noms[] = { "VILLE (sure)", "FORET", "ZONE ROUGE !" };
    iprintf("\x1b[2J");
    iprintf("\x1b[0;0H%s\n\nPV %d/%d\n", noms[zone], pv, pvMax());
    iprintf("Bois %d  Minerai %d\nArgent %d\n", bois, minerai, argent);
    iprintf("Epee +%d  Armure +%d\n", epee, armure);
    iprintf("\x1b[8;0H[ FORGER EPEE   3 bois 3 min ]");
    iprintf("\x1b[11;0H[ FORGER ARMURE 2 bois 5 min ]");
    iprintf("\x1b[14;0H[ BOIRE POTION  (%d)         ]", potions);
    iprintf("\x1b[17;0H[ VENDRE / ACHETER POTION    ]");
    iprintf("\x1b[20;0H%s", msg);
    iprintf("\x1b[22;0HCroix: bouger  A: agir");
}

static void mourir(void) {
    if (zone == ZONE_ROUGE) {
        bois = minerai = argent = epee = armure = potions = 0;
        msg = "Mort ! Tu as TOUT perdu.";
    } else msg = "Mort ! Retour en ville.";
    zone = VILLE; px = 7; py = 6; pv = pvMax();
    genererZone();
}

static void agir(void) {
    const int dx[] = {1,-1,0,0}, dy[] = {0,0,1,-1};
    for (int d = 0; d < 4; d++) {
        int x = px + dx[d], y = py + dy[d];
        if (x < 0 || y < 0 || x >= W || y >= H) continue;
        Mob *m = mobEn(x, y);
        if (m) {
            m->pv -= 3 + epee * 2;
            if (m->pv <= 0) { argent += zone == ZONE_ROUGE ? 15 : 5; msg = "Monstre vaincu !"; }
            else msg = "Tu frappes !";
            return;
        }
        int gain = zone == ZONE_ROUGE ? 3 : 1;
        if (carte[y][x] == ARBRE) { bois += gain; carte[y][x] = HERBE; msg = "Bois recolte."; return; }
        if (carte[y][x] == ROCHE) { minerai += gain; carte[y][x] = HERBE; msg = "Minerai recolte."; return; }
        if (carte[y][x] == FORGE) { msg = "Forge: touche l'ecran."; return; }
    }
    msg = "Rien a cote de toi.";
}

static void toucher(int ty) {
    int ligne = ty / 8;
    if (ligne >= 14 && ligne <= 15) {
        if (potions > 0) { potions--; pv = pvMax(); msg = "PV restaures."; }
        else msg = "Plus de potion.";
    } else if (zone != VILLE) {
        msg = "Seulement en ville !";
    } else if (ligne >= 8 && ligne <= 9) {
        if (bois >= 3 && minerai >= 3) { bois -= 3; minerai -= 3; epee++; msg = "Epee amelioree !"; }
        else msg = "Pas assez de ressources.";
    } else if (ligne >= 11 && ligne <= 12) {
        if (bois >= 2 && minerai >= 5) { bois -= 2; minerai -= 5; armure++; pv = pvMax(); msg = "Armure amelioree !"; }
        else msg = "Pas assez de ressources.";
    } else if (ligne >= 17 && ligne <= 18) {
        if (argent >= 10) { argent -= 10; potions++; msg = "Potion achetee (10)."; }
        else if (bois > 0) { argent += bois * 2; bois = 0; msg = "Bois vendu."; }
        else msg = "Pas assez d'argent.";
    }
}

static void deplacer(int dx, int dy) {
    int x = px + dx, y = py + dy;
    if (y < 0 || y >= H) return;
    if (x >= W) { if (zone < ZONE_ROUGE) { zone++; px = 0; genererZone(); } return; }
    if (x < 0)  { if (zone > VILLE) { zone--; px = W - 1; py = 6; genererZone(); } return; }
    if (carte[y][x] == HERBE && !mobEn(x, y)) { px = x; py = y; }
    if (zone == VILLE) pv = pvMax();
}

static void bougerMobs(void) {
    for (int i = 0; i < NB_MOBS; i++) {
        Mob *m = &mobs[i];
        if (m->pv <= 0) continue;
        if (abs(px - m->x) + abs(py - m->y) == 1) {
            pv -= zone == ZONE_ROUGE ? 4 : 2;
            msg = "Un monstre t'attaque !";
            redessiner = 1;
            if (pv <= 0) { mourir(); return; }
            continue;
        }
        int x = m->x, y = m->y;
        if (rand() % 2 && px != x) x += px > x ? 1 : -1;
        else if (py != y) y += py > y ? 1 : -1;
        if (carte[y][x] == HERBE && !mobEn(x, y) && !(x == px && y == py)) {
            m->x = x; m->y = y; redessiner = 1;
        }
    }
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    consoleDemoInit();          // texte sur l'ecran du bas
    genererZone();
    int image = 0, graine = 0;

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        int k = keysDown();
        if (k) { if (!graine) { graine = 1; srand(image + 1); } redessiner = 1; }
        if (k & KEY_UP) deplacer(0, -1);
        else if (k & KEY_DOWN) deplacer(0, 1);
        else if (k & KEY_LEFT) deplacer(-1, 0);
        else if (k & KEY_RIGHT) deplacer(1, 0);
        if (k & KEY_A) agir();
        if (k & KEY_TOUCH) { touchPosition t; touchRead(&t); toucher(t.py); }
        if (++image % 45 == 0) bougerMobs();
        if (redessiner) { dessinerCarte(); dessinerMenu(); redessiner = 0; }
    }
    return 0;
}
