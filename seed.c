#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define WIDTH 400
#define HEIGHT 400

int p[512];

//Algorithm (DJB2)
unsigned int hash_seed(const char* str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}


void init_noise(const char* seed_text) {
    unsigned int seed = hash_seed(seed_text);
    srand(seed); 

    for (int i = 0; i < 256; i++) {
        p[i] = i;
    }

    
    for (int i = 255; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = p[i];
        p[i] = p[j];
        p[j] = temp;
    }

    //Avoids buffer overflows
    for (int i = 0; i < 256; i++) {
        p[256 + i] = p[i];
    }
}
double fade(double t) {
    return t * t * t * (t * (t * 6 - 15) + 10); 
}

double lerp(double t, double a, double b) {
    return a + t * (b - a); 
}

double grad(int hash, double x, double y) {
    switch (hash & 3) {
        case 0: return  x + y;
        case 1: return -x + y;
        case 2: return  x - y;
        case 3: return -x - y;
        default: return 0;
    }
}

double perlin_noise(double x, double y) {
    int X = (int)floor(x) & 255;
    int Y = (int)floor(y) & 255;

    x -= floor(x);
    y -= floor(y);

    double u = fade(x);
    double v = fade(y);

    int aa = p[p[X] + Y];
    int ab = p[p[X] + Y + 1];
    int ba = p[p[X + 1] + Y];
    int bb = p[p[X + 1] + Y + 1];

    double x1 = lerp(u, grad(aa, x, y), grad(ba, x - 1, y));
    double x2 = lerp(u, grad(ab, x, y - 1), grad(bb, x - 1, y - 1));

    return lerp(v, x1, x2);
}

// Minecraft kike colors with heights
void get_terrain_color(double value, int *r, int *g, int *b) {
    if (value < 0.45) {         // deep water
        *r = 0;   *g = 0;   *b = 150;
    } else if (value < 0.50) {  //sand
        *r = 230; *g = 220; *b = 150;
    } else if (value < 0.75) {  //gras
        *r = 34;  *g = 139; *b = 34;
    } else if (value < 0.90) {  //stone
        *r = 112; *g = 128; *b = 144;
    } else {                    // snow
        *r = 255; *g = 255; *b = 255;
    }
}

int main() {
    const char* MEIN_SEED = "1337";
    printf("Initialisiere Welt mit Seed: '%s'...\n", MEIN_SEED);
    init_noise(MEIN_SEED);

    double grid[WIDTH][HEIGHT];
    double min_val = 999.0, max_val = -999.0;

    for (int x = 0; x < WIDTH; x++) {
        for (int y = 0; y < HEIGHT; y++) {
          
            double nx = (double)x / 40.0;
            double ny = (double)y / 40.0;

            // Oktaven zusammenrechnen
            double val = perlin_noise(nx, ny) + 0.5 * perlin_noise(nx * 2.0, ny * 2.0);
            grid[x][y] = val;

            if (val < min_val) min_val = val;
            if (val > max_val) max_val = val;
        }
    }

    //save as ppm image
    FILE *f = fopen("minecraft_map.ppm", "w");
    if (f == NULL) {
        printf("Fehler beim Erstellen der Datei!\n");
        return 1;
    }

    fprintf(f, "P3\n%d %d\n255\n", WIDTH, HEIGHT);

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            double norm_val = (grid[x][y] - min_val) / (max_val - min_val);

            int r, g, b;
            get_terrain_color(norm_val, &r, &g, &b);
            fprintf(f, "%d %d %d ", r, g, b);
        }
        fprintf(f, "\n");
    }
    fclose(f);
    printf("Fertig! Die Datei 'minecraft_map.ppm' wurde erstellt.\n");
    return 0;
}