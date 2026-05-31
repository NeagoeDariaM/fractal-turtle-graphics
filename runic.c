#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

//structură pentru fisierul .lsys
typedef struct {
	char *axioma;
	int nrules;
	char simboluri[256];
	int loaded;
	char *rule[256];
	char *file;
} lsystem;

//structură pentru retinerea informatiilor despre formatul ppm
typedef struct {
	int w;
	int h;
	unsigned char *color;
	int load;
} ppm;

//structură pentru comanda turtle
typedef struct {
	double x, y;
	double unghi;
	double pas;
	double orientare;
	unsigned char R, G, B;
} turtle;

//structură pentru un caracter din BDF
typedef struct {
	int encoding;
	int dwx, dwy;
	int bbx, bby;
	int bbxoff, bbyoff;
	char **bitmap;
} chr;

//structură pentru comanda font
typedef struct {
	char *name;
	char *file;
	int nchars;
	chr chars[256];
	int loaded;
} font;

//structură pentru undo și redo
typedef struct {
	lsystem state[2000];
	ppm imgstate[2000];
	turtle tstate[2000];
	font fstate[2000];
	char tip[2000][20];
	int top;
	int last;
} history;

char *strdup1(const char *s)
{
	if (!s) {
		return NULL;
	}

	char *p = malloc(strlen(s) + 1);

	if (!p) {
		return NULL;
	}
	strcpy(p, s);
	return p;
}

//subprogram pentru inițializarea structurilor
void init(lsystem *ls, ppm *img, turtle *t, font *f,
		  history *hist, turtle **stack, int *top)
{
	ls->loaded = 0;
	hist->top = 0;
	hist->last = 0;

	hist->state[0].loaded = 0;
	hist->fstate[0].loaded = 0;
	hist->fstate[0].name = NULL;
	hist->fstate[0].nchars = 0;

	img->color = NULL;
	img->load = 0;
	*stack = malloc(10000 * sizeof(turtle));

	if (!*stack) {
		fprintf(stderr, "Malloc failed\n");
		exit(1);
	}

	f->loaded = 0;
	f->name = NULL;
	f->nchars = 0;

	for (int i = 0; i < 256; i++) {
		f->chars[i].bitmap = NULL;
	}

	*top = -1;
	t->x = 0;
	t->y = 0;
	t->unghi = 0;
	t->pas = 0;
	t->orientare = 0;
	t->B = 0;
	t->G = 0;
	t->R = 0;
}

//subprogram care șterge new line-ul dintr-un șir
void removenewline(char *s)
{
	int n = strlen(s);
	if (n > 0 && s[n - 1] == '\n') {
		s[n - 1] = '\0';
	}
}

//subprogram care eliberează structura lsystem, ls
void freels(lsystem *ls)
{
	free(ls->axioma);
	ls->axioma = NULL;

	for (int i = 0; i < ls->nrules; i++) {
		free(ls->rule[i]);
		ls->rule[i] = NULL;
	}

	free(ls->file);
	ls->file = NULL;
	ls->loaded = 0;
	ls->nrules = 0;
}

//subprogram care pune informațiile din fisier in structura lsystem
int load(lsystem *ls, const char *file)
{
	if (ls->loaded) {
		freels(ls);
	}

	FILE *f = fopen(file, "r");
	if (!f) {
		printf("Failed to load %s\n", file);
		return 0;
	}

	ls->file = strdup1(file);
	char buffer[1024];
	fgets(buffer, sizeof(buffer), f);
	removenewline(buffer);

	if (ls->loaded && ls->axioma) {
		free(ls->axioma);
	}

	ls->axioma = strdup1(buffer);
	fgets(buffer, sizeof(buffer), f);
	ls->nrules = atoi(buffer);

	for (int i = 0; i < ls->nrules; i++) {
		char succ[1024];
		fscanf(f, " %c %s", &ls->simboluri[i], succ);
		if (ls->loaded && ls->rule[i]) {
			free(ls->rule[i]);
		}
		ls->rule[i] = strdup1(succ);
	}

	ls->loaded = 1;
	fclose(f);
	return 1;
}

//subpogram care se ocupă cu procesarea comenzii derive
char *derive(lsystem *ls, const char *orig)
{
	char *nou = malloc(10000000);
	if (!nou) {
		printf("Memory error\n");
		return NULL;
	}
	int p = 0, i = 0;

	while (orig[i] != '\0') {
		char c = orig[i];
		int e = 0;
		for (int j = 0; j < ls->nrules; j++) {
			if (c == ls->simboluri[j]) {
				int l = strlen(ls->rule[j]);
				memcpy(nou + p, ls->rule[j], l);
				p = p + l;
				e = 1;
				break;
			}
		}

		if (!e) {
			nou[p++] = c;
		}
		i++;
	}
	nou[p] = '\0';
	return nou;
}

//subprogramul aplică derive și returnează șirul final
char *nrderive(lsystem *ls, int deriv)
{
	char *temp = strdup1(ls->axioma);
	for (int i = 0; i < deriv; i++) {
		char *axiomanoua = derive(ls, temp);
		free(temp);
		temp = axiomanoua;
	}
	return temp;
}

//subprogram care copiază structura lsystem pentru redo/undo
lsystem copy(lsystem ls)
{
	lsystem final = {0};
	final.loaded = ls.loaded;

	if (!ls.loaded) {
		final.axioma = NULL;
		final.nrules = 0;
		return final;
	}

	final.axioma = strdup1(ls.axioma);
	final.nrules = ls.nrules;
	final.file = strdup1(ls.file);

	for (int i = 0; i < ls.nrules; i++) {
		final.simboluri[i] = ls.simboluri[i];
		final.rule[i] = strdup1(ls.rule[i]);
	}
	return final;
}

//subprogram care eliberează structura ppm, img
void freeppm(ppm *img)
{
	if (!img->load) {
		return;
	}

	img->w = 0;
	img->h = 0;
	img->load = 0;
	free(img->color);
	img->color = NULL;
}

//subprogram care extrage informațiile din fisierul
//ppm și le pune in structură
int loadppm(ppm *img, const char *image)
{
	if (img->load) {
		freeppm(img);
	}

	FILE *f = fopen(image, "rb");
	if (!f) {
		return 0;
	}

	char *buff = malloc(3);
	if (!buff) {
		fclose(f);
		return 0;
	}

	fscanf(f, "%2s", buff);
	free(buff);
	fscanf(f, "%d %d", &img->w, &img->h);
	img->color = malloc(3 * img->h * img->w);

	if (!img->color) {
		fclose(f);
		return 0;
	}

	int max;
	fscanf(f, "%d", &max);
	fgetc(f);
	fread(img->color, 3, img->w * img->h, f);
	fclose(f);
	img->load = 1;
	return 1;
}

//structura care desenează un pixel
void draw_pixel(ppm *img, int x, int y, unsigned char R, unsigned char G,
				unsigned char B)
{
	if (x < 0 || x >= img->w || y < 0 || y >= img->h) {
		return;
	}

	int poz = 3 * (y * img->w + x);
	img->color[poz] = R;
	img->color[poz + 1] = G;
	img->color[poz + 2] = B;
}

//structura care desenează o linie folosind algoritmul Bresenham
void draw_line(ppm *img, int x0, int y0, int x1, int y1, turtle *t)
{
	int dx = abs(x1 - x0);
	int sx;
	if (x0 < x1) {
		sx = 1;
	} else {
		sx = -1;
	}

	int dy = -abs(y1 - y0);
	int sy;
	if (y0 < y1) {
		sy = 1;
	} else {
		sy = -1;
	}
	int err = dx + dy;

	while (1) {
		draw_pixel(img, x0, y0, t->R, t->G, t->B);
		if (x0 == x1 && y0 == y1) {
			break;
		}

		int e2 = 2 * err;
		if (e2 >= dy) {
			err = err + dy;
			x0 = x0 + sx;
		}
		if (e2 <= dx) {
			err = err + dx;
			y0 = y0 + sy;
		}
	}
}

//subprogram care interpretează șirul lsystem
void sir(ppm *img, turtle *t, const char *sir, turtle stack[], int *top)
{
	int l = strlen(sir);
	for (int i = 0; i < l; i++) {

		if (sir[i] == 'F') {
			double rad = t->unghi * 3.1415926535 / 180.0;

			double nx = t->x + t->pas * cos(rad);
			double ny = t->y - t->pas * sin(rad);

			int x0 = (int)round(t->x);
			int y0 = (int)round(t->y);
			int x2 = (int)round(nx);
			int y2 = (int)round(ny);
			draw_line(img, x0, y0, x2, y2, t);
			t->x = nx;
			t->y = ny;
		}
		if (sir[i] == '+') {
			t->unghi = t->unghi + t->orientare;
		}
		if (sir[i] == '-') {
			t->unghi = t->unghi - t->orientare;
		}
		if (sir[i] == '[') {
			stack[++(*top)] = *t;
		}
		if (sir[i] == ']') {
			*t = stack[(*top)--];
		}
	}
}

//subprogram care salvează o imagine
int saveppm(ppm *img, const char *file)
{
	if (!img->load) {
		return 0;
	}
	FILE *f = fopen(file, "wb");
	if (!f) {
		return 0;
	}

	fprintf(f, "P6\n%d %d\n255\n", img->w, img->h);
	fwrite(img->color, 3, img->w * img->h, f);
	fclose(f);
	return 1;
}

//subprogram care copiază o imagine ppm pentru undo/redo
ppm copyppm(ppm img)
{
	ppm out = {0};
	if (!img.load) {
		return out;
	}

	out.w = img.w;
	out.h = img.h;
	out.load = img.load;

	if (img.load) {
		int s = 3 * img.w * img.h;
		out.color = malloc(s);
		if (!out.color) {
			return out;
		}
		memcpy(out.color, img.color, s);
	} else {
		out.color = NULL;
	}
	return out;
}

//subprogram care elibereză memoria pentru structura font
void freefont(font *f)
{
	if (!f->loaded) {
		return;
	}
	free(f->name);

	for (int i = 0; i < 256; i++) {
		chr *c = &f->chars[i];
		if (c->bitmap) {
			for (int r = 0; r < c->bby; r++) {
				free(c->bitmap[r]);
			}
			free(c->bitmap);
		}
		c->bitmap = NULL;
	}

	free(f->file);
	f->file = NULL;
	f->name = NULL;
	f->nchars = 0;
	f->loaded = 0;
}

//subprogram care reține un bitmap
void loadbitmap(chr *c, FILE *fp)
{
	if (c->bby <= 0) {
		c->bitmap = NULL;
		return;
	}
	c->bitmap = malloc(c->bby * sizeof(char *));
	if (!c->bitmap) {
		c->bby = 0;
		return;
	}

	char line[3000];
	for (int r = 0; r < c->bby; r++) {
		if (!fgets(line, sizeof(line), fp)) {

			for (int j = 0; j < r; j++) {
				free(c->bitmap[j]);
			}
			free(c->bitmap);
			c->bitmap = NULL;
			c->bby = 0;
			return;
		}

		removenewline(line);

		if (strlen(line) == 0) {
			c->bitmap[r] = strdup1("");
		} else {
			c->bitmap[r] = strdup1(line);
		}

		if (!c->bitmap[r]) {
			for (int j = 0; j < r; j++) {
				free(c->bitmap[j]);
			}
			free(c->bitmap);
			c->bitmap = NULL;
			c->bby = 0;
			return;
		}
	}
}

//subprogram care extrage informațiile din BDF și le procesează
int loadbdf(font *f, const char *fname)
{
	int ch = 0;
	FILE *fp = fopen(fname, "r");
	if (!fp) {
		return 0;
	}
	if (f->loaded) {
		freefont(f);
	}
	char line[40000];
	int ct = 0;
	chr *c = NULL;

	while (fgets(line, sizeof(line), fp)) {
		if (strncmp(line, "FONT ", 5) == 0) {
			char *name = line + 5;
			removenewline(name);

			while (*name == ' ' || *name == '\t') {
				name++;
			}
			f->name = strdup1(name);
		}
		if (strncmp(line, "CHARS", 5) == 0) {
			f->nchars = atoi(line + 6);
		}
		if (strncmp(line, "STARTCHAR", 9) == 0) {
			if (ch >= 256) {
				c = NULL;
				continue;
			}
			c = &f->chars[ch++];
			c->encoding = -1;
			c->bbx = 0;
			c->bby = 0;
			c->dwx = 0;
			c->dwy = 0;
			c->bbxoff = 0;
			c->bbyoff = 0;
			c->bitmap = NULL;
			ct++;
		}
		if (strncmp(line, "ENCODING", 8) == 0 && c) {
			c->encoding = atoi(line + 9);
		}
		if (strncmp(line, "DWIDTH", 6) == 0 && c) {
			if (sscanf(line + 7, "%d %d", &c->dwx, &c->dwy) != 2) {
				printf("Invalid command\n");
				continue;
			}
		}
		if (strncmp(line, "BBX", 3) == 0 && c) {
			if (sscanf(line + 4, "%d %d %d %d", &c->bbx, &c->bby,
					   &c->bbxoff, &c->bbyoff) != 4) {
				printf("Invalid command\n");
				continue;
			}
		}
		if (strncmp(line, "BITMAP", 6) == 0 && c) {
			loadbitmap(c, fp);
		}
		if (strncmp(line, "ENDFONT", 7) == 0) {
			break;
		}
	}
	fclose(fp);
	f->loaded = 1;
	return 1;
}

//subprogram care copiază structura font pentru undo/redo
font copyfont(font *f)
{
	font cf = {0};
	if (!f->loaded) {
		return cf;
	}
	cf.loaded = 1;
	cf.nchars = f->nchars;

	for (int i = 0; i < 256; i++) {
		cf.chars[i].encoding = f->chars[i].encoding;
		cf.chars[i].dwx = f->chars[i].dwx;
		cf.chars[i].dwy = f->chars[i].dwy;
		cf.chars[i].bbx = f->chars[i].bbx;
		cf.chars[i].bby = f->chars[i].bby;
		cf.chars[i].bbxoff = f->chars[i].bbxoff;
		cf.chars[i].bbyoff = f->chars[i].bbyoff;

		if (f->chars[i].bitmap) {
			cf.chars[i].bitmap = malloc(f->chars[i].bby * sizeof(char *));
			if (!cf.chars[i].bitmap) {
				continue;
			}

			for (int r = 0; r < f->chars[i].bby; r++) {
				if (f->chars[i].bitmap[r])
					cf.chars[i].bitmap[r] = strdup1(f->chars[i].bitmap[r]);
				else
					cf.chars[i].bitmap[r] = strdup1("");
			}
		} else {
			cf.chars[i].bitmap = NULL;
		}
	}
	cf.name = strdup1(f->name);
	cf.file = strdup1(f->file);
	return cf;
}

//subprogram care caută un caracter
chr *findchr(font *f, unsigned char code)
{
	if (!f->loaded) {
		return  NULL;
	}

	for (int i = 0; i < 256; i++) {
		if (f->chars[i].encoding == (int)code) {
			return &f->chars[i];
		}
	}
	return NULL;
}

//subprogram care transformă un hexazecimal
int hex(char c)
{
	if (c >= '0' && c <= '9') {
		return c - '0';
	}
	if (c >= 'A' && c <= 'F') {
		return 10 + (c - 'A');
	}
	if (c >= 'a' && c <= 'f') {
		return 10 + (c - 'a');
	}
	return 0;
}

//subprogram care desenează un caracter in PPM
void drawglyph(ppm *img, chr *c, int origin_x, int origin_y,
			   unsigned char R, unsigned char G, unsigned char B)
{
	int gx = origin_x + c->bbxoff;
	int gy = origin_y + c->bbyoff;

	for (int row = 0; row < c->bby; row++) {
		char *line = c->bitmap[row];
		int bit = 0;

		for (int k = 0; line[k] != '\0'; k++) {
			int v = hex(line[k]);
			for (int b = 3; b >= 0 && bit < c->bbx; b--) {

				if ((v >> b) & 1) {
					int lx = gx + bit;
					int ly = gy + (c->bby - 1 - row);

					int px = lx;
					int py = (img->h - 1) - ly;

					if (px >= 0 && px < img->w &&
						py >= 0 && py < img->h) {
						draw_pixel(img, px, py, R, G, B);
					}
				}
				bit++;
			}
		}
	}
}

//suprogram care desenază un text in imagine
void typetext(ppm *img, font *f, const char *text,
			  int start_x, int start_y,
			  unsigned char R, unsigned char G, unsigned char B)
{
	int x = start_x;
	int y = start_y;

	for (int i = 0; text[i] != '\0'; i++) {
		unsigned char ch = (unsigned char)text[i];

		chr *g = findchr(f, ch);
		if (!g) {
			continue;
		}
		if (g->bitmap) {
			drawglyph(img, g, x, y, R, G, B);
		}
		x += g->dwx;
		y += g->dwy;
	}
}

//subprogram care transformă octetii intr-un flux de biti
int bitstream(ppm *img, int **bits_out)
{
	int total_bytes = img->w * img->h * 3;
	int total_bits = total_bytes * 8;
	int *bits = malloc(total_bits * sizeof(int));

	if (!bits) {
		return 0;
	}
	int p = 0;

	for (int i = 0; i < total_bytes; i++) {
		unsigned char c = img->color[i];

		for (int b = 7; b >= 0; b--) {
			bits[p++] = (c >> b) & 1;
		}
	}
	*bits_out = bits;
	return total_bits;
}

//subprogram care verifică daca există o secventă de 4 biti la poitia i
//cu eroare
int iserror(int *bits, int i)
{
	if (bits[i] == 0 && bits[i + 1] == 0 && bits[i + 2] == 1 &&
		bits[i + 3] == 0) {
		return 0;
	}

	if (bits[i] == 1 && bits[i + 1] == 1 && bits[i + 2] == 0 &&
		bits[i + 3] == 1) {
		return 1;
	}
	return -1;
}

//subprogram care aplică o eroare pe un bit al unui octet
unsigned char biterror(unsigned char original, int bit_pos, int b)
{
	unsigned char mask = 1 << (7 - bit_pos);

	if (b == 1) {
		return original | mask;
	} else {
		return original & (~mask);
	}
}

//funcția ce procesează comanda lsystem și salvează in istoric starea
void commandlsystem(char *s, lsystem *ls, ppm *img, turtle *t,
					font *f, history *hist)
{
	char file[200];
	strcpy(file, s + 8);
	file[strlen(file) - 1] = '\0';

	if (load(ls, file)) {
		printf("Loaded %s (L-system with %d rules)\n", file, ls->nrules);
	
		for (int i = hist->top + 1; i <= hist->last; i++) {
			freels(&hist->state[i]);
		}
		hist->top++;
		hist->last = hist->top;
		freels(&hist->state[hist->top]);
		hist->state[hist->top] = copy(*ls);

		if (img->load) {
			freeppm(&hist->imgstate[hist->top]);
			hist->imgstate[hist->top] = copyppm(*img);
		} else {
			hist->imgstate[hist->top].load = 0;
			hist->imgstate[hist->top].color = NULL;
		}

		hist->tstate[hist->top] = *t;
		freefont(&hist->fstate[hist->top]);

		hist->fstate[hist->top] = copyfont(f);
		strcpy(hist->tip[hist->top], "LSYSTEM");
	}
}

//funcția ce procesează comanda derive
void commandderive(char *s, lsystem *ls)
{
	if (!ls->loaded) {
		printf("No L-system loaded\n");
		return;
	}

	int deriv = atoi(s + 7);
	char *rez = nrderive(ls, deriv);
	printf("%s\n", rez);
	free(rez);
}

//funcția ce procesează comanda undo pentru tot programul
//restaurează starea anterioară din istoric
void commandundo(lsystem *ls, ppm *img, turtle *t, font *f,
				 history *hist)
{
	if (hist->top == 0) {
		printf("Nothing to undo\n");
	} else {
		hist->top--;
		freels(ls);
		*ls = copy(hist->state[hist->top]);

		freeppm(img);
		*img = copyppm(hist->imgstate[hist->top]);
		*t = hist->tstate[hist->top];
		freefont(f);
		*f = copyfont(&hist->fstate[hist->top]);
	}
}

//funcția ce procesează comanda redo pentru tot programul
//reface starea urmaroare din istoric
void commmandredo(lsystem *ls, ppm *img, turtle *t, font *f,
				  history *hist, char *image)
{
	if (hist->top == hist->last) {
		printf("Nothing to redo\n");
	} else {
		hist->top++;
		freels(ls);
		*ls = copy(hist->state[hist->top]);

		freeppm(img);
		*img = copyppm(hist->imgstate[hist->top]);
		*t = hist->tstate[hist->top];
		freefont(f);
		*f = copyfont(&hist->fstate[hist->top]);
	
		if (strcmp(hist->tip[hist->top], "TURTLE") == 0) {
			printf("Drawing done\n");
		}
		if (strcmp(hist->tip[hist->top], "LSYSTEM") == 0) {
			printf("Loaded %s (L-system with %d rules)\n",
				   ls->file, ls->nrules);
		}
		if (strcmp(hist->tip[hist->top], "LOAD") == 0) {
			printf("Loaded %s (PPM image %dx%d)\n", image,
				   img->w, img->h);
		}
		if (strcmp(hist->tip[hist->top], "TYPE") == 0) {
			printf("Text written\n");
		}
		if (strcmp(hist->tip[hist->top], "FONT") == 0) {
			printf("Loaded %s (bitmap font %s)\n", f->file, f->name);
		}
	}
}

//funcția ce procesează comanda load
void commandload(char *s, ppm *img, lsystem *ls, turtle *t,
				 font *f, history *hist, char *image)
{
	strcpy(image, s + 5);
	image[strlen(image) - 1] = '\0';
	if (loadppm(img, image)) {
		printf("Loaded %s (PPM image %dx%d)\n", image, img->w, img->h);

		for (int i = hist->top + 1; i <= hist->last; i++) {
			freeppm(&hist->imgstate[i]);
			freels(&hist->state[i]);
			freefont(&hist->fstate[i]);
		}
	
		hist->top++;
		hist->last = hist->top;
		freels(&hist->state[hist->top]);
		hist->state[hist->top] = copy(*ls);

		freeppm(&hist->imgstate[hist->top]);
		hist->imgstate[hist->top] = copyppm(*img);
		hist->tstate[hist->top] = *t;
		strcpy(hist->tip[hist->top], "LOAD");

		freefont(&hist->fstate[hist->top]);
		hist->fstate[hist->top] = copyfont(f);

	} else {
		printf("Failed to load %s\n", image);
	}
}

//funcția ce procesează comanda turtle-generează sirul,
//miscă turtle si desenează
void commandturtle(char *s, lsystem *ls, ppm *img, turtle *t,
				   turtle *stack, int *top, font *f, history *hist)
{
	if (!ls->loaded) {
		printf("No L-system loaded\n");
		return;
	}
	if (!img->load) {
		printf("No image loaded\n");
		return;
	}
	char sn[7];
	int n;
	if (sscanf(s, "%s %lf %lf %lf %lf %lf %d %hhu %hhu %hhu", sn, &t->x,
			   &t->y, &t->pas, &t->unghi, &t->orientare, &n, &t->R,
			   &t->G, &t->B) != 10) {
		printf("Invalid command\n");
		return;
	}

	t->y = img->h - 1 - t->y;
	*top = -1;
	char *sirul = nrderive(ls, n);
	sir(img, t, sirul, stack, top);
	free(sirul);
	printf("Drawing done\n");

	for (int i = hist->top + 1; i <= hist->last; i++) {
		freeppm(&hist->imgstate[i]);
		freels(&hist->state[i]);
		freefont(&hist->fstate[i]);
	}

	hist->top++;
	hist->last = hist->top;
	freels(&hist->state[hist->top]);
	hist->state[hist->top] = copy(*ls);
	freeppm(&hist->imgstate[hist->top]);

	hist->imgstate[hist->top] = copyppm(*img);
	freefont(&hist->fstate[hist->top]);

	hist->fstate[hist->top] = copyfont(f);
	hist->tstate[hist->top] = *t;
	strcpy(hist->tip[hist->top], "TURTLE");
}

//funcția ce procesează comanda type-desenează text
void commandtype(char *s, ppm *img, font *f, lsystem *ls,
				 turtle *t, history *hist)
{
	if (!img->load) {
		printf("No image loaded\n");
		return;
	}
	if (!f->loaded) {
		printf("No font loaded\n");
		return;
	}

	char *p1 = strchr(s, '"');
	if (!p1) {
		printf("Invalid command\n");
		return;
	}

	char *p2 = strchr(p1 + 1, '"');
	if (!p2) {
		printf("Invalid command\n");
		return;
	}

	char text[1024];
	int len = p2 - p1 - 1;
	if (len < 0) {
		len = 0;
	}
	if (len > 1023) {
		len = 1023;
	}
	memcpy(text, p1 + 1, len);
	text[len] = '\0';
	int sx, sy;
	unsigned int R, G, B;

	if (sscanf(p2 + 1, "%d %d %u %u %u", &sx, &sy, &R, &G, &B) != 5) {
		printf("Invalid command\n");
		return;
	}
	typetext(img, f, text, sx, sy,
			 (unsigned char)R, (unsigned char)G, (unsigned char)B);
	printf("Text written\n");

	for (int i = hist->top + 1; i <= hist->last; i++) {
		freeppm(&hist->imgstate[i]);
		freels(&hist->state[i]);
		freefont(&hist->fstate[i]);
	}

	hist->top++;
	hist->last = hist->top;
	freels(&hist->state[hist->top]);
	hist->state[hist->top] = copy(*ls);
	freeppm(&hist->imgstate[hist->top]);

	hist->imgstate[hist->top] = copyppm(*img);
	hist->tstate[hist->top] = *t;

	freefont(&hist->fstate[hist->top]);
	hist->fstate[hist->top] = copyfont(f);
	strcpy(hist->tip[hist->top], "TYPE");
}

//funcția ce procesează comanda font-incarcă un font și salvează starea
void commandfont(char *s, font *f, lsystem *ls, ppm *img,
				 turtle *t, history *hist)
{
	char *fname = malloc(200);
	if (!fname) {
		printf("Memory error\n");
		return;
	}
	strcpy(fname, s + 5);
	fname[strlen(fname) - 1] = '\0';

	if (loadbdf(f, fname)) {
		f->file = strdup1(fname);
		printf("Loaded %s (bitmap font %s)\n", fname, f->name);
	
		for (int i = hist->top + 1; i <= hist->last; i++) {
			freeppm(&hist->imgstate[i]);
			freels(&hist->state[i]);
			freefont(&hist->fstate[i]);
		}
	
		hist->top++;
		hist->last = hist->top;
		freels(&hist->state[hist->top]);
		hist->state[hist->top] = copy(*ls);
		freeppm(&hist->imgstate[hist->top]);
	
		hist->imgstate[hist->top] = copyppm(*img);
		hist->tstate[hist->top] = *t;

		freefont(&hist->fstate[hist->top]);
		hist->fstate[hist->top] = copyfont(f);
		strcpy(hist->tip[hist->top], "FONT");
	} else {
		printf("Failed to load %s\n", fname);
	}
	free(fname);
}

//funcția ce procesează comanda save
void commandsave(char *s, ppm *img)
{
	if (!img->load) {
		printf("No image loaded\n");
		return;
	}
	char out[200];
	strcpy(out, s + 5);
	out[strlen(out) - 1] = '\0';

	if (saveppm(img, out)) {
		printf("Saved %s\n", out);
	}
}

//funcția ce procesează comanda bitcheck
void bitcheck(ppm *img)
{
	if (!img->load) {
		printf("No image loaded\n");
		return;
	}

	int *bits;
	int total_bits = bitstream(img, &bits);
	int total_bytes = img->w * img->h * 3;

	for (int i = 0; i < total_bits - 3; i++) {
		int b = iserror(bits, i);
		if (b == -1) {
			continue;
		}

		int bit_index = i + 2;
		int byte_index = bit_index / 8;
		int bit_pos = bit_index % 8;

		if (byte_index >= total_bytes) {
			continue;
		}

		int pixel_index = byte_index / 3;
		int channel = byte_index % 3;

		int x = pixel_index % img->w;
		int y = (img->h - 1) - (pixel_index / img->w);

		unsigned char R = img->color[pixel_index * 3 + 0];
		unsigned char G = img->color[pixel_index * 3 + 1];
		unsigned char B = img->color[pixel_index * 3 + 2];

		if (channel == 0) {
			R = biterror(R, bit_pos, b);
		} else if (channel == 1) {
			G = biterror(G, bit_pos, b);
		} else {
			B = biterror(B, bit_pos, b);
		}

	printf("Warning: pixel at (%d, %d) may be read as (%u, %u, %u)\n",
		   x, y, R, G, B);
	}

	free(bits);
}

int main(void)
{
	char s[3500], image[200];
	lsystem *ls = calloc(1, sizeof(lsystem));
	history *hist = calloc(1, sizeof(history));
	ppm *img = calloc(1, sizeof(ppm));
	turtle *t = calloc(1, sizeof(turtle));
	font *f = calloc(1, sizeof(font));

	if (!ls || !hist || !img || !t || !f) {
		printf("Allocation failed\n");
		return 1;
	}

	turtle *stack;
	int top;
	init(ls, img, t, f, hist, &stack, &top);
	//citește și procesează comenzile

	while (fgets(s, sizeof(s), stdin)) {
		int ok = 0;
		if (strncmp(s, "EXIT", 4) == 0) {
			ok = 1;
			break;
		}
		if (strncmp(s, "LSYSTEM", 7) == 0) {
			ok = 1;
			commandlsystem(s, ls, img, t, f, hist);
		}
		if (strncmp(s, "DERIVE", 6) == 0) {
			ok = 1;
			commandderive(s, ls);
		}
		if (strncmp(s, "UNDO", 4) == 0) {
			ok = 1;
			commandundo(ls, img, t, f, hist);
		}
		if (strncmp(s, "REDO", 4) == 0) {
			ok = 1;
			commmandredo(ls, img, t, f, hist, image);
		}
		if (strncmp(s, "LOAD", 4) == 0) {
			ok = 1;
			commandload(s, img, ls, t, f, hist, image);
		}
		if (strncmp(s, "TURTLE", 6) == 0) {
			ok = 1;
			commandturtle(s, ls, img, t, stack, &top, f, hist);
		}
		if (strncmp(s, "SAVE", 4) == 0) {
			ok = 1;
			commandsave(s, img);
		}
		if (strncmp(s, "FONT", 4) == 0) {
			ok = 1;
			commandfont(s, f, ls, img, t, hist);
		}
		if (strncmp(s, "TYPE", 4) == 0) {
			ok = 1;
			commandtype(s, img, f, ls, t, hist);
		}
		if (strncmp(s, "BITCHECK", 8) == 0) {
			ok = 1;
			bitcheck(img);
		}
		if (ok == 0) {
			printf("Invalid command\n");
		}
	}

	for (int i = 0; i <= hist->last; i++) {
		freels(&hist->state[i]);
		freeppm(&hist->imgstate[i]);
		freefont(&hist->fstate[i]);
	}

	free(hist);
	free(stack);
	freels(ls);
	freeppm(img);
	freefont(f);
	free(t);
	free(f);
	free(ls);
	free(img);
	return 0;
}
