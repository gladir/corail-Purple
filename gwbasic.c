/*
 @name: gwbasic.c
 @author: Sylvain Maltais (support@gladir.com)
 @created: 2026
 @website(https://www.gladir.com/corail)
 @website(https://www.gladir.com/gwbasic-0)
 @website(https://www.gladir.com/msdos-0)
 @abstract(Target: C99, POSIX ou Windows)

 Compilation : cc -O2 -o gwbasic gwbasic.c -lm
 Aucune dépendance autre que la bibliothèque standard du système.
*/

#ifndef _WIN32
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#endif

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <direct.h>
#include <io.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define isatty _isatty
#define chdir _chdir
#define rmdir _rmdir
#define getcwd _getcwd
#define make_dir(d) _mkdir(d)
#define EOL "\r\n"
#define ENVIRONMENT _environ
#else
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/statvfs.h>
#include <termios.h>
#include <unistd.h>
#define make_dir(d) mkdir(d, 0777)
#define EOL "\n"
extern char **environ;
#define ENVIRONMENT environ
#endif

#define VERSION "0.83"
#define MAX_LINE 2000
#define MAX_FILE 15
#define MAX_DIM 8
#define MAX_FOR 32
#define MAX_GOSUB 100
#define MAX_WHILE 32
#define MAX_PARM 8
#define MAX_FN_DEPTH 8
#define MAX_FIELD 256
#define MAX_NUM 1.701411834604692E+38
#define NK 215
#define PI 3.14159265358979323846

/* Table des mots réservés : les index 1 à 116 correspondent aux jetons $81 à
   $F4 du GW-BASIC, 128 à 164 aux jetons $FF81 à $FFA5, 165 à 204 aux jetons
   $FE81 à $FEA8 et 205 à 215 aux jetons $FD81 à $FD8B. */
static const char *const KW[NK + 1] = { "",
 "END","FOR","NEXT","DATA","INPUT","DIM","READ","LET","GOTO","RUN",
 "IF","RESTORE","GOSUB","RETURN","REM","STOP","PRINT","CLEAR","LIST","NEW",
 "ON","WAIT","DEF","POKE","CONT","","","OUT","LPRINT","LLIST",
 "","WIDTH","ELSE","TRON","TROFF","SWAP","ERASE","EDIT","ERROR","RESUME",
 "DELETE","AUTO","RENUM","DEFSTR","DEFINT","DEFSNG","DEFDBL","LINE","WHILE","WEND",
 "CALL","","","","WRITE","OPTION","RANDOMIZE","OPEN","CLOSE","LOAD",
 "MERGE","SAVE","COLOR","CLS","MOTOR","BSAVE","BLOAD","SOUND","BEEP","PSET",
 "PRESET","SCREEN","KEY","LOCATE","","TO","THEN","TAB(","STEP","USR",
 "FN","SPC(","NOT","ERL","ERR","STRING$","USING","INSTR","","VARPTR",
 "CSRLIN","POINT","OFF","INKEY$","","","","","","",
 "","","","","","","","","","AND",
 "OR","XOR","EQV","IMP","MOD","","HELP","SLEEP","CAT","CLR",
 "LTRIM$","RTRIM$","TRIM$","","","","","LEFT$","RIGHT$","MID$",
 "SGN","INT","ABS","SQR","RND","SIN","LOG","EXP","COS","TAN",
 "ATN","FRE","INP","POS","LEN","STR$","VAL","ASC","CHR$","PEEK",
 "SPACE$","OCT$","HEX$","LPOS","CINT","CSNG","CDBL","FIX","PEN","STICK",
 "STRIG","EOF","LOC","LOF","FILES","FIELD","SYSTEM","NAME","LSET","RSET",
 "KILL","PUT","GET","RESET","COMMON","CHAIN","DATE$","TIME$","PAINT","COM",
 "CIRCLE","DRAW","PLAY","TIMER","ERDEV","IOCTL","CHDIR","MKDIR","RMDIR","SHELL",
 "ENVIRON","VIEW","WINDOW","PMAP","PALETTE","LCOPY","CALLS","","","",
 "PCOPY","","LOCK","UNLOCK","CVI","CVS","CVD","MKI$","MKS$","MKD$",
 "","","","","EXTERR"
};

enum {
 kEND=1,kFOR=2,kNEXT=3,kDATA=4,kINPUT=5,kDIM=6,kREAD=7,kLET=8,kGOTO=9,kRUN=10,
 kIF=11,kRESTORE=12,kGOSUB=13,kRETURN=14,kREM=15,kSTOP=16,kPRINT=17,kCLEAR=18,
 kLIST=19,kNEW=20,kON=21,kWAIT=22,kDEF=23,kPOKE=24,kCONT=25,kOUT=28,kLPRINT=29,
 kLLIST=30,kWIDTH=32,kELSE=33,kTRON=34,kTROFF=35,kSWAP=36,kERASE=37,kEDIT=38,
 kERROR=39,kRESUME=40,kDELETE=41,kAUTO=42,kRENUM=43,kDEFSTR=44,kDEFINT=45,
 kDEFSNG=46,kDEFDBL=47,kLINE=48,kWHILE=49,kWEND=50,kCALL=51,kWRITE=55,
 kOPTION=56,kRANDOMIZE=57,kOPEN=58,kCLOSE=59,kLOAD=60,kMERGE=61,kSAVE=62,
 kCOLOR=63,kCLS=64,kMOTOR=65,kBSAVE=66,kBLOAD=67,kSOUND=68,kBEEP=69,kPSET=70,
 kPRESET=71,kSCREEN=72,kKEY=73,kLOCATE=74,kTO=76,kTHEN=77,kTAB=78,kSTEP=79,
 kUSR=80,kFN=81,kSPC=82,kNOT=83,kERL=84,kERR=85,kSTRING=86,kUSING=87,kINSTR=88,
 kVARPTR=90,kCSRLIN=91,kPOINT=92,kOFF=93,kINKEY=94,kAND=110,kOR=111,kXOR=112,
 kEQV=113,kIMP=114,kMOD=115,kHELP=117,kSLEEP=118,kCAT=119,kCLR=120,kLTRIM=121,
 kRTRIM=122,kTRIM=123,
 kLEFT=128,kRIGHT=129,kMID=130,kSGN=131,kINT=132,kABS=133,kSQR=134,kRND=135,
 kSIN=136,kLOG=137,kEXP=138,kCOS=139,kTAN=140,kATN=141,kFRE=142,kINP=143,
 kPOS=144,kLEN=145,kSTR=146,kVAL=147,kASC=148,kCHR=149,kPEEK=150,kSPACE=151,
 kOCT=152,kHEX=153,kLPOS=154,kCINT=155,kCSNG=156,kCDBL=157,kFIX=158,kPEN=159,
 kSTICK=160,kSTRIG=161,kEOF=162,kLOC=163,kLOF=164,kFILES=165,kFIELD=166,
 kSYSTEM=167,kNAME=168,kLSET=169,kRSET=170,kKILL=171,kPUT=172,kGET=173,
 kRESET=174,kCOMMON=175,kCHAIN=176,kDATE=177,kTIME=178,kPAINT=179,kCOM=180,
 kCIRCLE=181,kDRAW=182,kPLAY=183,kTIMER=184,kERDEV=185,kIOCTL=186,kCHDIR=187,
 kMKDIR=188,kRMDIR=189,kSHELL=190,kENVIRON=191,kVIEW=192,kWINDOW=193,kPMAP=194,
 kPALETTE=195,kLCOPY=196,kCALLS=197,kPCOPY=201,kLOCK=203,kUNLOCK=204,kCVI=205,
 kCVS=206,kCVD=207,kMKI=208,kMKS=209,kMKD=210,kEXTERR=215
};

/* Messages d'erreur (numéros identiques à ceux du GW-BASIC) */
static const char *const ERRMSG[77] = { "",
 "NEXT sans FOR","Erreur de syntaxe","RETURN sans GOSUB","Plus de DATA",
 "Appel de fonction illégal","Dépassement de capacité","Mémoire insuffisante",
 "Numéro de ligne indéfini","Indice hors limites","Définition en double",
 "Division par zéro","Illégal en mode direct","Types incompatibles",
 "Plus d'espace pour les chaînes","Chaîne trop longue",
 "Formule de chaîne trop complexe","Impossible de continuer",
 "Fonction utilisateur non définie","Pas de RESUME","RESUME sans erreur","",
 "Opérande manquant","Débordement du tampon de ligne",
 "Délai du périphérique dépassé","Défaillance du périphérique","FOR sans NEXT",
 "Plus de papier","","WHILE sans WEND","WEND sans WHILE",
 "","","","","","","","","","","","","","","","","","","",
 "Débordement de FIELD","Erreur interne","Mauvais numéro de fichier",
 "Fichier introuvable","Mauvais mode de fichier","Fichier déjà ouvert","",
 "Erreur d'E/S du périphérique","Le fichier existe déjà","","","Disque plein",
 "Lecture au-delà de la fin","Mauvais numéro d'enregistrement",
 "Mauvais nom de fichier","","Instruction directe dans le fichier",
 "Trop de fichiers","Périphérique non disponible",
 "Débordement du tampon de communication","Permission refusée",
 "Disque pas prêt","Erreur de support du disque","Fonction avancée",
 "Renommage entre disques","Erreur d'accès chemin/fichier",
 "Chemin introuvable"
};

#define MSG_BREAK "Interrompu"
#define MSG_AT_LINE " à la ligne "

/* ----- Types -------------------------------------------------------------- */

/* Chaîne BASIC temporaire : au plus 255 octets, les zéros sont permis. */
typedef struct { int n; unsigned char s[256]; } Str;
/* Chaîne BASIC rangée dans une variable (NULL = chaîne vide). */
typedef struct { unsigned char n; unsigned char d[]; } BStr;

/* Référence à une variable ou à un élément de tableau. */
typedef struct { char t; void *p; } Ref;

typedef struct Var {
 struct Var *next;
 char name[42];
 union { double d; unsigned char raw[8]; BStr *s; } v;
} Var;

typedef struct Arr {
 struct Arr *next;
 char name[42];
 int ndim, dim[MAX_DIM];
 long count, size;
 unsigned char *data;
} Arr;

typedef struct Fn { struct Fn *next; char name[42]; int lp, pos; } Fn;

typedef struct { int num; char *text; } Line;
typedef struct { Ref r; double lim, stp; int lp, pos; } ForRec;
typedef struct { int lp, pos, fsp, wsp, jmp, ev; } GosubRec;
typedef struct { int lp, pos; } WhileRec;
typedef struct { int f, ofs, len; BStr **p; } Field;

typedef struct {
 FILE *h;
 int mode, col, look, reclen, eof;
 long cnt, rec;
 unsigned char *buf;
} File;

/* ----- Variables globales -------------------------------------------------- */

static Line prog[MAX_LINE];
static int nLines = 0;
static char currLine[256], directLine[256];
static int currLen = 0, currPos = 0, currLinePtr = 0, stmtPtr = 0, stmtPos = 0;
static char editBuf[2100];
static int forceLine = -1, errNum = 0, errLin = 0, onErrLine = 0;
static int inHandler = 0, resPtr = 0, resPos = 0;
static int jumped = 0, stopExec = 0, terminated = 0, tron = 0, keyFunction = 0;
static int contOk = 0, contJump = 0, contPtr = 0, contPos = 0;
static jmp_buf errJmp;

/* Accumulateur : type (%, !, #, $), valeur numérique et chaîne */
static char vt = '!';
static double vn = 0;
static Str vs;

static Var *varList = NULL;
static Arr *arrList = NULL;
static Fn *fnList = NULL;
static char defT[26];
static int optBase = 0, fnDepth = 0, evDepth = 0;
static ForRec forStk[MAX_FOR];
static GosubRec gosubStk[MAX_GOSUB];
static WhileRec whileStk[MAX_WHILE];
static int forSP = 0, gosubSP = 0, whileSP = 0;
static int dataPtr = 1, dataPos = 0, dataLine = 0, dataIn = 0;
static uint32_t rndX = 0;
static int outF = 0, lpCol = 0;
static File files[MAX_FILE + 1];
static Field fields[MAX_FIELD];
static int nFields = 0;
static char fileName[256];
static char keyList[11][16];
static int autoLine = 10, autoStep = 10, isAuto = 0, isEdit = 0, showOk = 1;
static int defSeg = 0;
static unsigned char mem[65536];
static int pollCnt = 0;
static int pOct = 4, pLen = 4, pTempo = 120, drawScale = 4;
static int evLine[30], evSt[30], evPend[30];
static double timerInt = 1, timerRef = 0;
static char commonStr[256] = ",";
static char envList[64][256];
static int envCnt = 0;

/* Écran texte */
static int scrW = 80, vTop = 1, vBot = 24, scrRow = 1, scrCol = 0;
static int tty = 0, ttyOut = 0;
static volatile sig_atomic_t breakFlag = 0;

/* Écran graphique */
#define MAX_GW 640
#define MAX_GH 350
static int inGraph = 0, gMode = 0, gw = 640, gh = 200, glx = 0, gly = 0;
static int gCol = 0, gRow = 0, gFore = 15, gBack = 0, gDirty = 0;
static double gLast = 0;
static unsigned char pix[MAX_GW * MAX_GH];
static struct { char ch[5]; int color; } gText[25][80];
static int palette[16];
static int viewOn = 0, winOn = 0, winScr = 0;
static int vx1, vy1, vx2, vy2, vox = 0, voy = 0;
static double wx1 = 0, wy1 = 0, wx2 = 1, wy2 = 1;

/* ----- Utilitaires --------------------------------------------------------- */

static void err(int n) { longjmp(errJmp, n); }
static void synErr(void) { err(2); }

static void *alloc(size_t n) {
 void *p = calloc(1, n ? n : 1);
 if(!p) err(7);
 return p;
}

static void strSet(Str *d, const void *s, int n) {
 if(n < 0) n = 0;
 if(n > 255) n = 255;
 memmove(d->s, s, n);
 d->n = n;
 d->s[n] = 0;
}

static void strC(Str *d, const char *s) { strSet(d, s, (int)strlen(s)); }

static void strRep(Str *d, int c, int n) {
 if(n < 0) n = 0;
 if(n > 255) n = 255;
 memset(d->s, c, n);
 d->n = n;
 d->s[n] = 0;
}

/* Copie bornée d'une chaîne C */
static void copyz(char *d, const char *s, size_t size) {
 size_t n = strlen(s);
 if(n >= size) n = size - 1;
 memmove(d, s, n);
 d[n] = 0;
}

static void ltrimz(char *s) {
 size_t i = 0;
 while(s[i] == ' ' || s[i] == '\t') i++;
 if(i) memmove(s, s + i, strlen(s + i) + 1);
}

static void upper(char *s) {
 for(; *s; s++) *s = (char)toupper((unsigned char)*s);
}

static int isAlpha_(int c) { return c >= 'A' && c <= 'Z'; }
static int isDig(int c) { return c >= '0' && c <= '9'; }
static int isName(int c) { return isAlpha_(c) || isDig(c) || c == '.'; }
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static long roundI(double x) {
 if(x > 2.0E9) return 2000000000L;
 if(x < -2.0E9) return -2000000000L;
 return x >= 0 ? (long)(x + 0.5) : -(long)(0.5 - x);
}

static int cint(double x) {
 if(x <= -32768.5 || x >= 32767.5) err(6);
 return (int)roundI(x);
}

static int toWord(double x) { return (int)(roundI(x) & 0xFFFF); }

static double nowSec(void) {
 struct timeval tv;
 gettimeofday(&tv, NULL);
 return (double)tv.tv_sec + tv.tv_usec / 1e6;
}

static void sleepMs(double ms) {
 if(ms <= 0) return;
 if(ms > 3600000) ms = 3600000;
#ifdef _WIN32
 Sleep((DWORD)ms);
#else
 struct timespec t;
 t.tv_sec = (time_t)(ms / 1000);
 t.tv_nsec = (long)((ms - (double)t.tv_sec * 1000) * 1e6);
 nanosleep(&t, NULL); /* Interrompu par Ctrl+C */
#endif
}

/* ----- Analyse du texte de la ligne courante ------------------------------- */

static int cur(void) {
 return currPos < currLen ? (unsigned char)currLine[currPos] : 0;
}

static void skipSp(void) {
 while(currPos < currLen && (currLine[currPos] == ' ' || currLine[currPos] == '\t')) currPos++;
}

static int nextCh(void) {
 skipSp();
 return cur();
}

/* Numéro du jeton situé en s[p], ou 0 */
static int tokIn(const char *s, int len, int p) {
 if(p >= len) return 0;
 int c = (unsigned char)s[p];
 if(c == 0xFF) return p + 1 < len ? (unsigned char)s[p + 1] : 0;
 return c >= 0x81 ? c - 0x80 : 0;
}

static int tokAt(int p) { return tokIn(currLine, currLen, p); }

static int peekTok(void) {
 skipSp();
 return tokAt(currPos);
}

static void skipTok(void) { currPos += cur() == 0xFF ? 2 : 1; }

static int acceptTok(int t) {
 if(peekTok() != t) return 0;
 skipTok();
 return 1;
}

static void expectTok(int t) { if(!acceptTok(t)) synErr(); }

static int accept(int c) {
 if(nextCh() != c) return 0;
 currPos++;
 return 1;
}

static void expect(int c) { if(!accept(c)) synErr(); }

static int isDigitNext(void) { return isDig(nextCh()); }

static int endOfStmt(void) {
 int c = nextCh();
 return c == 0 || c == ':' || c == '\'' || tokAt(currPos) == kELSE;
}

/* Vrai s'il y a un paramètre avant la virgule ou la fin de l'instruction */
static int hasArg(void) { return !endOfStmt() && nextCh() != ','; }

static void skipString(void) {
 do currPos++;
 while(currPos < currLen && currLine[currPos] != '"');
 currPos++;
}

/* Avance jusqu'à la fin d'un DATA (':' hors guillemets) */
static void skipData(void) {
 int q = 0;
 while(currPos < currLen) {
  if(currLine[currPos] == '"') q = !q;
  else if(currLine[currPos] == ':' && !q) return;
  currPos++;
 }
}

/* Avance jusqu'à la fin de l'instruction courante */
static void skipStmt(void) {
 while(currPos < currLen) {
  int c = (unsigned char)currLine[currPos];
  if(c == '"') skipString();
  else if(c == ':' || c == '\'' || tokAt(currPos) == kELSE) return;
  else currPos += c == 0xFF ? 2 : 1;
 }
}

/* Lecture d'un nom de variable, avec son suffixe de type */
static void readName(char *k) {
 int n = 0, t;
 skipSp();
 while(isName(cur())) {
  if(n < 40) k[n++] = (char)cur();
  currPos++;
 }
 t = cur();
 if(t == '%' || t == '!' || t == '#' || t == '$') currPos++;
 else t = n && isAlpha_(k[0]) ? defT[k[0] - 'A'] : '!';
 k[n++] = (char)t;
 k[n] = 0;
}

static void readWord(char *k, int size) {
 int n = 0;
 skipSp();
 while(isAlpha_(cur())) {
  if(n < size - 1) k[n++] = (char)cur();
  currPos++;
 }
 k[n] = 0;
}

static int acceptWord(const char *w) {
 char k[16];
 readWord(k, sizeof k);
 return !strcmp(k, w);
}

static int parseLineNum(void) {
 long l = 0;
 if(!isDigitNext()) synErr();
 while(isDig(cur())) {
  if(l < 100000) l = l * 10 + cur() - '0';
  currPos++;
 }
 if(l > 65529) synErr();
 return (int)l;
}

/* ----- Liste des lignes du programme (positions à partir de 1) ------------- */

static int findLine(int n, int *i) {
 int l = 0, h = nLines - 1;
 while(l <= h) {
  int m = (l + h) >> 1;
  if(prog[m].num == n) {
   if(i) *i = m + 1;
   return 1;
  }
  if(prog[m].num < n) l = m + 1;
  else h = m - 1;
 }
 if(i) *i = l + 1;
 return 0;
}

static void removeLine(int i) {
 free(prog[i - 1].text);
 memmove(prog + i - 1, prog + i, (nLines - i) * sizeof(Line));
 nLines--;
}

/* Retourne 0 ou un numéro d'erreur. */
static int storeLine(int n, const char *text) {
 int i;
 size_t len = strlen(text);
 if(findLine(n, &i)) removeLine(i);
 if(!len) return 0;
 if(nLines >= MAX_LINE) return 7;
 char *t = malloc(len + 1);
 if(!t) return 7;
 memcpy(t, text, len + 1);
 memmove(prog + i, prog + i - 1, (nLines - i + 1) * sizeof(Line));
 prog[i - 1].num = n;
 prog[i - 1].text = t;
 nLines++;
 return 0;
}

static void freeLines(void) {
 while(nLines) free(prog[--nLines].text);
}

static void loadLine(int p) {
 const char *s = p == 0 ? directLine : p <= nLines ? prog[p - 1].text : "";
 copyz(currLine, s, sizeof currLine);
 currLen = (int)strlen(currLine);
 currLinePtr = p;
}

/* ----- Conversion en jetons (comme le « cruncher » du GW-BASIC) ------------ */

typedef struct { char *d; int n, max; } Buf;

static void put(Buf *b, int c) {
 if(b->n < b->max) b->d[b->n++] = (char)c;
}

static void putStr(Buf *b, const char *s) {
 while(*s) put(b, *s++);
}

static void putTok(Buf *b, int k) {
 if(k <= 126) put(b, 0x80 + k);
 else if(b->n + 1 < b->max) {
  put(b, 0xFF);
  put(b, k);
 }
}

/* Jeton et longueur du mot réservé à la position i */
static int matchKW(const char *s, int i, int *l) {
 int len = (int)strlen(s), k, n, j;
 if(i + 4 < len && up(s[i]) == 'G' && up(s[i + 1]) == 'O' && s[i + 2] == ' ') {
  for(j = i + 2; j + 1 < len && s[j] == ' '; j++);
  if(up(s[j]) == 'T' && up(s[j + 1]) == 'O') { *l = j + 2 - i; return kGOTO; }
  if(up(s[j]) == 'S' && up(s[j + 1]) == 'U' && up(s[j + 2]) == 'B') { *l = j + 3 - i; return kGOSUB; }
 }
 for(k = 1; k <= NK; k++) {
  n = (int)strlen(KW[k]);
  if(!n || i + n > len) continue;
  for(j = 0; j < n && up(s[i + j]) == KW[k][j]; j++);
  if(j < n) continue;
  if(KW[k][n - 1] == '(' || k == kFN || k == kUSR || i + n >= len || !isName(up(s[i + n]))) {
   *l = n;
   return k;
  }
 }
 return 0;
}

/* Conversion d'une ligne en jetons, out doit contenir 256 octets */
static void crunch(const char *s, char *out) {
 Buf r = { out, 0, 255 };
 int i = 0, len = (int)strlen(s), inQ = 0, lit = 0, dataM = 0, k, l;
 while(i < len) {
  int c = (unsigned char)s[i];
  if(lit) put(&r, c);
  else if(c == '"') { inQ = !inQ; put(&r, c); }
  else if(inQ) put(&r, c);
  else if(dataM) { put(&r, c); if(c == ':') dataM = 0; }
  else if(c == '\'') { lit = 1; put(&r, c); }
  else if(c == '?') putTok(&r, kPRINT);
  else if(isAlpha_(up(c))) {
   k = matchKW(s, i, &l);
   if(k) {
    putTok(&r, k);
    i += l;
    if(k == kREM) lit = 1;
    if(k == kDATA) dataM = 1;
    continue;
   }
   while(i < len && isName(up((unsigned char)s[i]))) put(&r, up((unsigned char)s[i++]));
   continue;
  } else if(isDig(c) || c == '.') {
   while(i < len && (isDig(s[i]) || s[i] == '.')) put(&r, s[i++]);
   if(i + 1 < len && (up(s[i]) == 'E' || up(s[i]) == 'D') && strchr("0123456789+-", s[i + 1])) {
    put(&r, up(s[i]));
    put(&r, s[i + 1]);
    i += 2;
    while(i < len && isDig(s[i])) put(&r, s[i++]);
   }
   continue;
  } else if(c == '&') {
   put(&r, c);
   i++;
   while(i < len && strchr("0123456789ABCDEFHO", up((unsigned char)s[i]))) put(&r, up((unsigned char)s[i++]));
   continue;
  } else if(c < 0x80) put(&r, c);
  i++;
 }
 out[r.n] = 0;
}

/* Conversion inverse, pour LIST et SAVE */
static void detok(const char *s, char *out, int size) {
 Buf r = { out, 0, size - 1 };
 int i, len = (int)strlen(s), inQ = 0, lit = 0, dataM = 0, t;
 for(i = 0; i < len; i++) {
  int c = (unsigned char)s[i];
  if(lit) put(&r, c);
  else if(c == '"') { inQ = !inQ; put(&r, c); }
  else if(inQ) put(&r, c);
  else if(dataM) { put(&r, c); if(c == ':') dataM = 0; }
  else if(c == '\'') { lit = 1; put(&r, c); }
  else if(c >= 0x81) {
   if(c == 0xFF) t = ++i < len ? (unsigned char)s[i] : 0;
   else t = c - 0x80;
   if(t <= NK) putStr(&r, KW[t]);
   if(t == kREM) lit = 1;
   if(t == kDATA) dataM = 1;
  } else put(&r, c);
 }
 out[r.n] = 0;
}

/* ----- Écran --------------------------------------------------------------- */

/* Page de code 437 (programmes DOS), caractères 128 à 255 */
static const char CP437[] =
 "ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐"
 "└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■ ";

/* Longueur de la séquence UTF-8 débutant en s, ou 0 si elle est invalide */
static int utf8Len(const unsigned char *s, int n) {
 int l, i;
 if(s[0] < 0x80) return 1;
 if(s[0] >= 0xC2 && s[0] <= 0xDF) l = 2;
 else if((s[0] & 0xF0) == 0xE0) l = 3;
 else if(s[0] >= 0xF0 && s[0] <= 0xF4) l = 4;
 else return 0;
 if(l > n) return 0;
 for(i = 1; i < l; i++) if((s[i] & 0xC0) != 0x80) return 0;
 return l;
}

/* Convertit en UTF-8 (out : au moins 3*n+1 octets). Retourne la longueur. */
static int toUtf8(const unsigned char *s, int n, char *out) {
 int i, l, r = 0, valid = 1;
 for(i = 0; i < n; i += l) {
  l = utf8Len(s + i, n - i);
  if(!l) { valid = 0; break; }
 }
 if(valid) {
  memcpy(out, s, n);
  r = n;
 } else {
  for(i = 0; i < n; i++) {
   if(s[i] < 0x80) out[r++] = (char)s[i];
   else {
    const unsigned char *p = (const unsigned char *)CP437;
    for(l = s[i] - 128; l > 0; l--) p += utf8Len(p, 4);
    l = utf8Len(p, 4);
    memcpy(out + r, p, l);
    r += l;
   }
  }
 }
 out[r] = 0;
 return r;
}

static void ansi(const char *fmt, ...) {
 va_list a;
 if(!ttyOut) return;
 fputs("\033[", stdout);
 va_start(a, fmt);
 vprintf(fmt, a);
 va_end(a);
}

/* Écrit du texte sur l'écran en suivant la position du curseur */
static void scrWrite(const void *s, int n) {
 static char u[3 * 2100 + 1];
 int i, len;
 if(n <= 0) return;
 if(n > 2100) n = 2100;
 len = toUtf8(s, n, u);
 fwrite(u, 1, len, stdout);
 for(i = 0; i < len; i++) {
  unsigned char c = (unsigned char)u[i];
  if(c == '\r') scrCol = 0;
  else if(c == '\n') {
   scrCol = 0;
   if(scrRow < vBot) scrRow++;
  } else if(c >= 0x20 && (c & 0xC0) != 0x80) {
   if(++scrCol > scrW) {
    scrCol = 1;
    if(scrRow < vBot) scrRow++;
   }
  }
 }
}

static void newLine(void) {
 putchar('\n');
 scrCol = 0;
 if(scrRow < vBot) scrRow++;
}

static void grNewLine(void) {
 gCol = 0;
 if(gRow < 23) gRow++;
}

static void grOut(const void *s, int n) {
 static char u[3 * 2100 + 1];
 int i, l, len;
 if(n > 2100) n = 2100;
 len = toUtf8(s, n, u);
 for(i = 0; i < len; i += l) {
  l = utf8Len((unsigned char *)u + i, len - i);
  if(!l) l = 1;
  if(u[i] == '\r') grNewLine();
  else if((unsigned char)u[i] >= ' ') {
   if(gCol >= scrW) grNewLine();
   memcpy(gText[gRow][gCol].ch, u + i, l);
   gText[gRow][gCol].ch[l] = 0;
   gText[gRow][gCol].color = gFore;
   gCol++;
  }
 }
 gDirty = 1;
}

/* En mode graphique sur un terminal, le texte fait partie de l'image */
static int graphText(void) { return inGraph && ttyOut; }

static void outB(const void *s, int n) {
 if(n <= 0) return;
 if(outF == 0) {
  if(graphText()) grOut(s, n);
  else scrWrite(s, n);
 } else if(outF == -1) {
  FILE *f = fopen("LPT1.TXT", "ab");
  if(f) {
   fwrite(s, 1, n, f);
   fclose(f);
  }
  lpCol += n;
 } else {
  File *f = &files[outF];
  fseek(f->h, 0, SEEK_CUR);
  if(fwrite(s, 1, n, f->h) != (size_t)n) err(57);
  f->col += n;
  f->cnt += n;
 }
}

static void outS(const char *s) { outB(s, (int)strlen(s)); }

static void outSpaces(int n) {
 Str s;
 strRep(&s, ' ', n);
 outB(s.s, s.n);
}

static void outLn(void) {
 if(outF == 0) {
  if(graphText()) grNewLine();
  else newLine();
 } else if(outF == -1) {
  FILE *f = fopen("LPT1.TXT", "ab");
  if(f) {
   fputs(EOL, f);
   fclose(f);
  }
  lpCol = 0;
 } else {
  File *f = &files[outF];
  fseek(f->h, 0, SEEK_CUR);
  if(fputs(EOL, f->h) < 0) err(57);
  f->col = 0;
 }
}

static int outCol(void) {
 if(outF == 0) return graphText() ? gCol : scrCol;
 if(outF == -1) return lpCol;
 return files[outF].col;
}

static int outWidth(void) {
 if(outF == 0) return scrW;
 return outF == -1 ? 80 : 255;
}

static const char *errText(int n) {
 return n >= 1 && n <= 76 && ERRMSG[n][0] ? ERRMSG[n] : "Erreur non imprimable";
}

static void screenMsg(const char *s) {
 outF = 0;
 if(outCol() > 0) outLn();
 outS(s);
 outLn();
}

/* Division par zéro et dépassement : un message, puis l'exécution continue */
static void softErr(int n) {
 if(onErrLine && !inHandler) err(n);
 int f = outF;
 screenMsg(errText(n));
 outF = f;
}

static void showFunctionKey(void) {
 int i, j, n;
 if(inGraph || !ttyOut) return;
 fputs("\0337\033[25;1H\033[2K", stdout);
 if(keyFunction) {
  n = scrW / 8;
  for(i = 1; i <= n; i++) {
   char t[7];
   int l = 0;
   for(j = 0; keyList[i][j] && l < 6; j++) if(keyList[i][j] != '\r') t[l++] = keyList[i][j];
   t[l] = 0;
   printf("\033[0m%d\033[7m%s\033[0m", i % 10, t);
   if(i < n) printf("%*s", 7 - l, "");
  }
 }
 fputs("\0338", stdout);
}

static void clearScreen(void) {
 ansi("2J");
 ansi("%d;1H", vTop);
 if(!ttyOut && scrCol > 0) putchar('\n');
 scrRow = vTop;
 scrCol = 0;
}

/* ----- Image du mode graphique --------------------------------------------- */

/* Couleur RVB d'une des 64 couleurs EGA */
static void egaRGB(int v, int *r, int *g, int *b) {
 *r = ((v >> 2) & 1) * 170 + ((v >> 5) & 1) * 85;
 *g = ((v >> 1) & 1) * 170 + ((v >> 4) & 1) * 85;
 *b = (v & 1) * 170 + ((v >> 3) & 1) * 85;
}

static void setRGB(int layer, int color) {
 int r, g, b;
 egaRGB(palette[color & 15], &r, &g, &b);
 printf("\033[%d;2;%d;%d;%dm", layer, r, g, b);
}

static void resetPalette(void) {
 static const int def[16] = { 0, 1, 2, 3, 4, 5, 20, 7, 56, 57, 58, 59, 60, 61, 62, 63 };
 memcpy(palette, def, sizeof palette);
}

/* Affiche l'écran graphique dans le terminal : 80 colonnes sur 25 lignes,
   deux points par caractère (demi-blocs, couleurs 24 bits). */
static void renderGraph(void) {
 static int count[50][80][16];
 int x, y, c, row, bw, textW;
 if(!inGraph || !ttyOut || !gDirty) return;
 gDirty = 0;
 gLast = nowSec();
 bw = gw / 80;
 memset(count, 0, sizeof count);
 for(y = 0; y < gh; y++)
  for(x = 0; x < gw; x++)
   if((c = pix[y * gw + x]) != 0) count[y * 50 / gh][x / bw][c & 15]++;
 textW = 80 / scrW;
 if(textW < 1) textW = 1;
 /* Chaque rangée est positionnée : aucun saut de ligne, donc aucun défilement */
 for(row = 0; row < 25; row++) {
  printf("\033[%d;1H", row + 1);
  for(x = 0; x < 80; x++) {
   int cell = x / textW, half[2];
   if(gText[row][cell].ch[0]) {
    if(x % textW == 0) {
     setRGB(48, gBack);
     setRGB(38, gText[row][cell].color);
     printf("%s%*s", gText[row][cell].ch, textW - 1, "");
    }
    continue;
   }
   /* La couleur la plus fréquente du bloc, pour conserver les traits fins */
   for(y = 0; y < 2; y++) {
    int best = 0;
    half[y] = gBack;
    for(c = 1; c < 16; c++)
     if(count[2 * row + y][x][c] > best) {
      best = count[2 * row + y][x][c];
      half[y] = c;
     }
   }
   setRGB(38, half[0]);
   setRGB(48, half[1]);
   fputs("▀", stdout);
  }
  fputs("\033[0m", stdout);
 }
 /* Le curseur est placé là où le texte suivant sera écrit */
 printf("\033[%d;%dH", gRow + 1, gCol * textW + 1);
 fflush(stdout);
}

/* ----- Terminal et clavier -------------------------------------------------- */

static unsigned char keyBuf[64];
static int keyLen = 0, eofCount = 0;

static void closeAll(void);

#ifndef _WIN32
static struct termios savedTerm;
static int rawOn = 0;

static void rawMode(int on) {
 struct termios t;
 if(!tty || on == rawOn) return;
 if(on) {
  t = savedTerm;
  t.c_lflag &= ~(ICANON | ECHO | IEXTEN);
  t.c_iflag &= ~(ICRNL | IXON);
  t.c_cc[VMIN] = 1;
  t.c_cc[VTIME] = 0;
  tcsetattr(0, TCSANOW, &t);
 } else tcsetattr(0, TCSANOW, &savedTerm);
 rawOn = on;
}
#else
static void rawMode(int on) { (void)on; }
#endif

static void onSigInt(int sig) {
 breakFlag = 1;
#ifdef _WIN32
 signal(sig, onSigInt);
#else
 (void)sig;
#endif
}

#ifndef _WIN32
static void onSigTerm(int sig) {
 if(rawOn) tcsetattr(0, TCSANOW, &savedTerm);
 if(write(1, "\033[0m\033[r", 7) < 0) {}
 _exit(128 + sig);
}

/* Après Ctrl+Z puis « fg », il faut rétablir le mode du terminal */
static void onSigCont(int sig) {
 (void)sig;
 if(rawOn) {
  rawOn = 0;
  rawMode(1);
 }
}
#endif

static void initTerminal(void) {
 ttyOut = isatty(1) != 0;
 tty = ttyOut && isatty(0);
#ifdef _WIN32
 {
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD m = 0;
  SetConsoleOutputCP(65001);
  if(GetConsoleMode(h, &m)) SetConsoleMode(h, m | 0x0004 /* séquences ANSI */);
 }
 signal(SIGINT, onSigInt);
#else
 struct sigaction sa;
 memset(&sa, 0, sizeof sa);
 sigemptyset(&sa.sa_mask);
 sa.sa_handler = onSigInt; /* Sans SA_RESTART : les lectures sont interrompues */
 sigaction(SIGINT, &sa, NULL);
 if(tty && tcgetattr(0, &savedTerm) == 0) {
  sa.sa_handler = onSigTerm;
  sigaction(SIGTERM, &sa, NULL);
  sigaction(SIGHUP, &sa, NULL);
  sa.sa_handler = onSigCont;
  sigaction(SIGCONT, &sa, NULL);
  rawMode(1);
 } else tty = 0;
#endif
}

static int termColumns(void) {
#ifdef _WIN32
 CONSOLE_SCREEN_BUFFER_INFO i;
 if(GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &i))
  return i.srWindow.Right - i.srWindow.Left + 1;
#else
 struct winsize w;
 if(ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) return w.ws_col;
#endif
 return 80;
}

/* Fin de l'entrée : on quitte l'interpréteur */
static void quit(void) {
 closeAll();
 renderGraph();
 if(ttyOut) fputs("\033[0m\033[r\033[2J\033[H", stdout);
 rawMode(0);
 exit(0);
}

#ifndef _WIN32
static int inputReady(int ms) {
 fd_set r;
 struct timeval tv = { ms / 1000, (ms % 1000) * 1000 };
 FD_ZERO(&r);
 FD_SET(0, &r);
 return select(1, &r, NULL, NULL, &tv) > 0;
}

/* Octet suivant du terminal, ou -1 après le délai */
static int readByte(int ms) {
 unsigned char c;
 ssize_t n;
 if(!inputReady(ms)) return -1;
 n = read(0, &c, 1);
 if(n == 1) return c;
 if(n == 0 || errno != EINTR) quit();
 return -1;
}
#endif

/* Lit une touche d'un terminal. Les touches étendues donnent les deux octets
   du PC (0, code de balayage). Retourne le nombre d'octets, 0 si aucune. */
static int readKey(int ms, unsigned char k[2]) {
#ifdef _WIN32
 int c;
 while(!_kbhit()) {
  if(ms <= 0 || breakFlag) return 0;
  Sleep(10);
  ms -= 10;
 }
 c = _getch();
 if(c == 0 || c == 0xE0) {
  k[0] = 0;
  k[1] = (unsigned char)_getch();
  return 2;
 }
 k[0] = (unsigned char)c;
 return 1;
#else
 /* Codes de balayage des lettres A à Z, pour Alt+lettre */
 static const unsigned char scan[26] = { 30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
                                         49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44 };
 int c = readByte(ms), d, num = 0, code = 0;
 if(c < 0) return 0;
 if(c != 27) {
  k[0] = (unsigned char)(c == '\n' ? '\r' : c == 127 ? 8 : c);
  return 1;
 }
 d = readByte(30);
 if(d < 0) {
  k[0] = 27;
  return 1;
 }
 k[0] = 0;
 if(d == '[' || d == 'O') {
  int c2 = readByte(30), first = 1;
  while(c2 >= 0 && (isDig(c2) || c2 == ';')) {
   if(c2 == ';') first = 0;
   else if(first) num = num * 10 + c2 - '0';
   c2 = readByte(30);
  }
  switch(c2) {
   case 'A': code = 72; break;
   case 'B': code = 80; break;
   case 'C': code = 77; break;
   case 'D': code = 75; break;
   case 'H': code = 71; break;
   case 'F': code = 79; break;
   case 'P': case 'Q': case 'R': case 'S': code = 59 + c2 - 'P'; break;
   case '~':
    if(num == 1 || num == 7) code = 71;
    else if(num == 2) code = 82;
    else if(num == 3) code = 83;
    else if(num == 4 || num == 8) code = 79;
    else if(num >= 11 && num <= 15) code = 59 + num - 11;
    else if(num >= 17 && num <= 21) code = 64 + num - 17;
    break;
  }
 } else if(isalpha(d)) code = scan[toupper(d) - 'A'];
 if(!code) return 0;
 k[1] = (unsigned char)code;
 return 2;
#endif
}

static void pushKey(const unsigned char *k, int n) {
 static const int fkeys[4] = { 72, 75, 77, 80 };
 int e = 0, i;
 if(n == 2) {
  if(k[1] >= 59 && k[1] <= 68) e = k[1] - 58;
  for(i = 0; i < 4; i++) if(k[1] == fkeys[i]) e = 11 + i;
 }
 if(e && evSt[e]) evPend[e] = 1;
 else if(n == 1 && k[0] == 3) breakFlag = 1;
 else if(keyLen + n <= 18) {
  memcpy(keyBuf + keyLen, k, n);
  keyLen += n;
 }
}

static void pollKey(void) {
 unsigned char k[2];
 int n, guard = 0;
 if(!tty) return;
 fflush(stdout);
 while(guard++ < 32 && (n = readKey(0, k)) > 0) pushKey(k, n);
}

static void shiftKeys(int n) {
 keyLen -= n;
 memmove(keyBuf, keyBuf + n, keyLen);
}

/* Entrée redirigée : un caractère à la fois */
static void pipeKey(void) {
 int c = getchar();
 if(c == EOF) {
  if(breakFlag && errno == EINTR) clearerr(stdin);
  else {
   /* Évite une boucle sans fin quand l'entrée redirigée est épuisée */
   if(++eofCount > 10000) quit();
  }
  return;
 }
 keyBuf[keyLen++] = (unsigned char)(c == '\n' ? '\r' : c);
}

static void inkey(Str *r) {
 int n;
 if(tty) {
  pollKey();
  if(inGraph && nowSec() - gLast > 0.1) renderGraph();
  if(!keyLen) sleepMs(1);
 } else {
  fflush(stdout);
  if(!keyLen) pipeKey();
 }
 if(!keyLen) {
  strC(r, "");
  return;
 }
 n = keyBuf[0] == 0 && keyLen > 1 ? 2 : 1;
 strSet(r, keyBuf, n);
 shiftKeys(n);
}

/* Attend une touche. Retourne 3 après Ctrl+C. */
static int getKey(void) {
 int c;
 renderGraph();
 fflush(stdout);
 while(!keyLen) {
  if(breakFlag) return 3;
  if(tty) {
   unsigned char k[2];
   int n = readKey(100, k);
   if(n) pushKey(k, n);
  } else {
   pipeKey();
   if(!keyLen && !breakFlag) quit();
  }
 }
 c = keyBuf[0];
 shiftKeys(1);
 return c;
}

/* ----- Éditeur de ligne (invite, INPUT, LINE INPUT, AUTO, EDIT) ------------ */

static int isCont(char c) { return ((unsigned char)c & 0xC0) == 0x80; }

/* Nombre de colonnes occupées par les n premiers octets */
static int columns(const char *s, int n) {
 int i, c = 0;
 for(i = 0; i < n; i++) if(!isCont(s[i])) c++;
 return c;
}

/* Édite la ligne s (au moins 256 octets). Retourne 0 après Ctrl+C. */
static int editLine(char *s) {
 static const int altKey[35] = {
  0, kWIDTH, kELSE, kRUN, kTHEN, 0, kUSING, kINPUT, kOPEN, kPRINT, 0, 0, 0, 0,
  kAUTO, kSCREEN, kDELETE, kFOR, kGOTO, kHEX, 0, kKEY, kLOCATE, 0, 0, 0, 0, 0, 0,
  kXOR, kCOLOR, kVAL, kBSAVE, kNEXT, kMOTOR };
 int i, ins = 0, done = 0, old = 0, up_ = 0, width, start;
 char ext[32];

 renderGraph();
 if(!tty) {
  /* Sans terminal : lecture d'une ligne complète */
  char buf[1024];
  int n;
  fflush(stdout);
  if(s[0]) {
   scrWrite(s, (int)strlen(s));
   newLine();
  }
  if(breakFlag) {
   breakFlag = 0;
   return 0;
  }
  if(!fgets(buf, sizeof buf, stdin)) {
   if(breakFlag) {
    breakFlag = 0;
    clearerr(stdin);
    return 0;
   }
   quit();
  }
  n = (int)strlen(buf);
  if(n && buf[n - 1] != '\n') {
   int c;
   while((c = getchar()) != EOF && c != '\n');
  }
  while(n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
  copyz(s, buf, 255);
  scrWrite(s, (int)strlen(s));
  if(!isatty(0)) newLine();
  else {
   scrCol = 0;
  }
  return 1;
 }

 width = termColumns();
 start = (graphText() ? gCol * (80 / scrW) : scrCol) % width;
 i = (int)strlen(s);
 for(;;) {
  int len = (int)strlen(s), total = columns(s, len), pos = start + columns(s, i), end;
  /* Réaffichage complet depuis le début de la saisie */
  if(up_) printf("\033[%dA", up_);
  putchar('\r');
  if(start) printf("\033[%dC", start);
  fputs(s, stdout);
  if(old > total) printf("%*s", old - total, "");
  end = start + (old > total ? old : total);
  if(end && end % width == 0) fputs(" \r", stdout);
  old = total;
  if(end / width - pos / width > 0) printf("\033[%dA", end / width - pos / width);
  putchar('\r');
  if(pos % width) printf("\033[%dC", pos % width);
  up_ = pos / width;
  fflush(stdout);
  if(done) break;

  unsigned char k[2];
  int n = 0, fromBuf = 0;
  /* On attend une touche sans réafficher la ligne inutilement */
  while(!keyLen && !breakFlag && !(n = readKey(200, k)));
  if(keyLen) {
   n = keyBuf[0] == 0 && keyLen > 1 ? 2 : 1;
   memcpy(k, keyBuf, n);
   shiftKeys(n);
   fromBuf = 1;
  }
  if(breakFlag || (n == 1 && k[0] == 3 && !fromBuf)) {
   breakFlag = 0;
   if(total && (start + total) / width > up_) printf("\033[%dB", (start + total) / width - up_);
   return 0;
  }
  if(!n) continue;
  ext[0] = 0;
  if(n == 2) {
   int c = k[1];
   if(c >= 16 && c <= 50) {
    if(altKey[c - 16]) snprintf(ext, sizeof ext, "%s ", KW[altKey[c - 16]]);
   } else if(c >= 59 && c <= 68) strcpy(ext, keyList[c - 58]);
   else if(c == 71) i = 0;
   else if(c == 75) {
    while(i > 0 && isCont(s[--i]));
   } else if(c == 77) {
    if(i < len) while(isCont(s[++i]));
   } else if(c == 79) i = len;
   else if(c == 82) ins = !ins;
   else if(c == 83 && i < len) {
    int j = i + 1;
    while(isCont(s[j])) j++;
    memmove(s + i, s + j, len - j + 1);
   }
  } else if(k[0] == 8) {
   if(i > 0) {
    int j = i;
    while(i > 0 && isCont(s[--i]));
    memmove(s + i, s + j, len - j + 1);
   }
  } else if(k[0] == '\r') done = 1;
  else if(k[0] == 27) {
   s[0] = 0;
   i = 0;
  } else if(k[0] >= ' ' || k[0] == '\t') {
   ext[0] = (char)(k[0] == '\t' ? ' ' : k[0]);
   ext[1] = 0;
  }
  if(ext[0]) {
   int e = (int)strlen(ext), del = 0;
   if(ext[e - 1] == '\r') {
    ext[--e] = 0;
    done = 1;
   }
   /* Mode surfrappe par défaut, comme sous DOS */
   if(!ins && !isCont(ext[0]))
    for(int m = columns(ext, e); m > 0 && i + del < len; m--) {
     del++;
     while(isCont(s[i + del])) del++;
    }
   if(len - del + e <= 254) {
    memmove(s + i + e, s + i + del, len - i - del + 1);
    memcpy(s + i, ext, e);
    i += e;
   }
  }
  if(done) i = (int)strlen(s);
 }
 if(!graphText()) {
  scrCol = 0;
  putchar('\n');
  if(scrRow < vBot) scrRow++;
 } else printf("\n");
 fflush(stdout);
 return 1;
}

/* ----- Valeurs numériques --------------------------------------------------- */

static char maxT(char a, char b) {
 if(a == '#' || b == '#') return '#';
 return a == '!' || b == '!' ? '!' : '%';
}

static void fix(double x, char t) {
 if(isnan(x)) err(5);
 if(fabs(x) > MAX_NUM) {
  softErr(6);
  x = x < 0 ? -MAX_NUM : MAX_NUM;
 }
 if(t == '%' && (x < -32768 || x > 32767)) t = '!';
 if(t == '!') x = (float)x;
 vn = x;
 vt = t;
}

static void fixI(long i) { fix((double)i, '%'); }
static void needNum(void) { if(vt == '$') err(13); }
static void needStr(void) { if(vt != '$') err(13); }

static void setStr(const void *s, int n) {
 strSet(&vs, s, n);
 vt = '$';
}

static void setStrZ(const char *s) { setStr(s, (int)strlen(s)); }

static int toInt(void) {
 needNum();
 return cint(vn);
}

static int toByte(void) {
 int i = toInt();
 if(i < 0 || i > 255) err(5);
 return i;
}

/* Conversion d'un nombre en texte selon les règles du GW-BASIC : 7 chiffres
   en simple précision, 16 en double précision. out : 48 octets. */
static void numToStr(double x, char t, char *out) {
 int neg = x < 0, p, e, n, k, i;
 char s[48], d[24], *q;
 if(neg) x = -x;
 if(t == '%') sprintf(s, "%ld", roundI(x));
 else if(x == 0) strcpy(s, "0");
 else {
  p = t == '#' ? 16 : 7;
  /* 18 chiffres significatifs : x = 0,D x 10^(e+1) */
  sprintf(s, "%.17e", x);
  for(q = s, n = 0; *q != 'e'; q++) if(isDig(*q)) d[n++] = *q;
  d[n] = 0;
  e = atoi(q + 1);
  if(n > p) {
   int inc = d[p] >= '5';
   d[p] = 0;
   if(inc) {
    for(i = p - 1; i >= 0 && d[i] == '9'; i--) d[i] = '0';
    if(i < 0) {
     d[0] = '1';
     e++;
    } else d[i]++;
   }
  }
  n = (int)strlen(d);
  while(n > 1 && d[n - 1] == '0') n--;
  d[n] = 0;
  k = e + 1;
  if(k > p || (k <= 0 && n - k > p)) {
   sprintf(s, "%c%s%s%c%c%02d", d[0], n > 1 ? "." : "", d + 1, t == '#' ? 'D' : 'E',
           k < 1 ? '-' : '+', abs(k - 1));
  } else if(k <= 0) {
   s[0] = '.';
   memset(s + 1, '0', -k);
   strcpy(s + 1 - k, d);
  } else if(n <= k) {
   strcpy(s, d);
   memset(s + n, '0', k - n);
   s[k] = 0;
  } else sprintf(s, "%.*s.%s", k, d, d + k);
 }
 sprintf(out, "%c%s", neg ? '-' : ' ', s);
}

/* Lecture d'un nombre (constante, VAL, INPUT, READ). En mode lenient, les
   espaces sont ignorés et le signe est permis. */
typedef struct { const char *s; int p, lenient; } Scan;

static int sc(Scan *z) {
 if(z->lenient) while(z->s[z->p] == ' ' || z->s[z->p] == '\t') z->p++;
 return up((unsigned char)z->s[z->p]);
}

/* Retourne 1 si un nombre a été lu ; *code reçoit un éventuel numéro d'erreur */
static int scanNum(const char *s, int *pp, int lenient, double *px, char *pt, int *code) {
 Scan z = { s, *pp, lenient };
 double x = 0;
 char t = '!';
 int neg = 0, any = 0, c = sc(&z);
 *code = 0;
 if(lenient && (c == '+' || c == '-')) {
  neg = c == '-';
  z.p++;
  c = sc(&z);
 }
 if(c == '&') {
  long l = 0;
  int b = 8, i;
  z.p++;
  c = sc(&z);
  if(c == 'H') { b = 16; z.p++; }
  else if(c == 'O') z.p++;
  for(;;) {
   c = sc(&z);
   i = isDig(c) ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
   if(i >= b) break;
   l = l * b + i;
   z.p++;
   any = 1;
   if(l > 65535) {
    *code = 6;
    l = 0;
   }
  }
  if(l > 32767) l -= 65536;
  x = (double)l;
  t = '%';
 } else {
  char m[40];
  int nm = 0, dot = 0, expS = 0, dig = 0, frac = 0, expV = 0;
  for(;;) {
   c = sc(&z);
   if(isDig(c)) {
    any = 1;
    if(!nm && c == '0') { if(dot) frac++; }
    else if(nm < 20) { m[nm++] = (char)c; if(dot) frac++; }
    else if(!dot) frac--;
    if(nm) dig++;
   } else if(c == '.' && !dot) dot = 1;
   else break;
   z.p++;
  }
  if(any && (c == 'E' || c == 'D')) {
   int i = z.p, expNeg = 0, letter = c;
   z.p++;
   c = sc(&z);
   if(c == '+' || c == '-') { expNeg = c == '-'; z.p++; }
   if(isDig(sc(&z))) {
    expS = 1;
    if(letter == 'D') t = '#';
    while(isDig(c = sc(&z))) {
     if(expV < 1000) expV = expV * 10 + c - '0';
     z.p++;
    }
    if(expNeg) expV = -expV;
   } else z.p = i;
  }
  c = sc(&z);
  if(!lenient && (c == '%' || c == '!' || c == '#')) {
   t = (char)c;
   z.p++;
  } else if(!expS) {
   if(dig > 7) t = '#';
   else if(!dot) t = '%';
  }
  if(nm) {
   expV -= frac;
   if(nm + expV > 39) {
    softErr(6);
    x = MAX_NUM;
   } else if(nm + expV >= -38) {
    sprintf(m + nm, "E%d", expV);
    x = strtod(m, NULL);
   }
   if(x > MAX_NUM) x = MAX_NUM;
  }
  if(t == '%' && x > 32767) {
   if(c == '%' && !lenient) *code = 6;
   t = '!';
  }
 }
 if(!any) z.p = *pp;
 if(neg) x = -x;
 if(t == '%') {
  if(x < -32768 || x > 32767) {
   *code = 6;
   x = 0;
  }
  x = (double)roundI(x);
 } else if(t == '!') x = (float)x;
 *pp = z.p;
 *px = x;
 *pt = t;
 return any;
}

/* ----- Variables et tableaux ------------------------------------------------ */

static int eSize(char t) {
 return t == '%' ? 2 : t == '!' ? 4 : t == '#' ? 8 : (int)sizeof(BStr *);
}

static void setStrP(BStr **p, const void *s, int n) {
 BStr *b = NULL;
 if(n > 255) n = 255;
 if(n > 0) {
  b = alloc(sizeof(BStr) + n);
  b->n = (unsigned char)n;
  memcpy(b->d, s, n);
 }
 free(*p);
 *p = b;
}

static void getStrP(BStr **p, Str *d) {
 if(*p) strSet(d, (*p)->d, (*p)->n);
 else strSet(d, "", 0);
}

static void loadNumAt(char t, const void *p, double *x) {
 if(t == '%') { int16_t v; memcpy(&v, p, 2); *x = v; }
 else if(t == '!') { float v; memcpy(&v, p, 4); *x = v; }
 else memcpy(x, p, 8);
}

static double loadNum(Ref r) {
 double x;
 loadNumAt(r.t, r.p, &x);
 return x;
}

static void storeNum(Ref r, double x) {
 if(r.t == '%') { int16_t v = (int16_t)cint(x); memcpy(r.p, &v, 2); }
 else if(r.t == '!') { float v = (float)x; memcpy(r.p, &v, 4); }
 else memcpy(r.p, &x, 8);
}

static void loadRef(Ref r) {
 vt = r.t;
 if(r.t == '$') getStrP(r.p, &vs);
 else vn = loadNum(r);
}

/* Range l'accumulateur dans la variable */
static void storeVal(Ref r) {
 if((r.t == '$') != (vt == '$')) err(13);
 if(r.t == '$') setStrP(r.p, vs.s, vs.n);
 else storeNum(r, vn);
}

static Var *findVar(const char *k) {
 Var *v;
 for(v = varList; v && strcmp(v->name, k); v = v->next);
 return v;
}

static Arr *findArr(const char *k) {
 Arr *a;
 for(a = arrList; a && strcmp(a->name, k); a = a->next);
 return a;
}

static Arr *makeArr(const char *k, int n, const int *d) {
 char t = k[strlen(k) - 1];
 long count = 1, size = t == '$' ? 4 : eSize(t);
 int i;
 for(i = 0; i < n; i++) {
  if(d[i] < optBase) err(9);
  count *= d[i] - optBase + 1;
  if(count * size > 65520) err(7);
 }
 Arr *a = alloc(sizeof(Arr));
 strcpy(a->name, k);
 a->ndim = n;
 for(i = 0; i < n; i++) a->dim[i] = d[i];
 a->count = count;
 a->size = count * eSize(t);
 a->data = calloc(a->size, 1);
 if(!a->data) {
  free(a);
  err(7);
 }
 a->next = arrList;
 arrList = a;
 return a;
}

static Ref varRef(const char *k) {
 Var *v = findVar(k);
 if(!v) {
  v = alloc(sizeof(Var));
  strcpy(v->name, k);
  v->next = varList;
  varList = v;
 }
 Ref r = { k[strlen(k) - 1], &v->v };
 return r;
}

static void evaluate(void);

/* Analyse d'une référence de variable (scalaire ou élément de tableau) */
static Ref getVarRef(void) {
 char k[42];
 int sub[MAX_DIM], n = 0, i;
 long idx = 0;
 if(!isAlpha_(nextCh())) synErr();
 readName(k);
 if(cur() != '(' && cur() != '[') return varRef(k);
 currPos++;
 do {
  if(n >= MAX_DIM) err(9);
  evaluate();
  sub[n++] = toInt();
 } while(accept(','));
 if(!(accept(')') || accept(']'))) synErr();
 Arr *a = findArr(k);
 if(!a) {
  int dm[MAX_DIM];
  for(i = 0; i < n; i++) dm[i] = 10;
  a = makeArr(k, n, dm);
 }
 if(a->ndim != n) err(9);
 for(i = 0; i < n; i++) {
  if(sub[i] < optBase || sub[i] > a->dim[i]) err(9);
  idx = idx * (a->dim[i] - optBase + 1) + sub[i] - optBase;
 }
 Ref r = { k[strlen(k) - 1], NULL };
 r.p = a->data + idx * eSize(r.t);
 return r;
}

/* ----- Fichiers -------------------------------------------------------------- */

#define EOFC 0x1A

static int fPeek(int n) {
 File *f = &files[n];
 if(f->look < 0) {
  int c = fgetc(f->h);
  f->look = c == EOF ? EOFC : c;
 }
 return f->look;
}

static int fGet(int n) {
 int c = fPeek(n);
 if(c != EOFC) {
  files[n].look = -1;
  files[n].cnt++;
 }
 return c;
}

static int fEof(int n) { return fPeek(n) == EOFC; }

static int checkFile(int n, char m) {
 if(n < 1 || n > MAX_FILE || !files[n].h) err(52);
 int mode = files[n].mode;
 if((m == 'I' && mode != 'I') || (m == 'O' && mode != 'O' && mode != 'A') ||
    (m == 'R' && mode != 'R')) err(54);
 return n;
}

static long fileLength(int n) {
 struct stat s;
 fflush(files[n].h);
 return fstat(fileno(files[n].h), &s) == 0 ? (long)s.st_size : 0;
}

/* Retire les champs d'un fichier (f) ou d'une variable (p) ; 0 et NULL = tous */
static void dropFields(int f, const void *p) {
 int i, j = 0;
 for(i = 0; i < nFields; i++)
  if(!((f == 0 || fields[i].f == f) && (!p || fields[i].p == p))) fields[j++] = fields[i];
 nFields = j;
}

static void closeFile(int n) {
 if(!files[n].h) return;
 fclose(files[n].h);
 free(files[n].buf);
 if(files[n].mode == 'R') dropFields(n, NULL);
 memset(&files[n], 0, sizeof files[n]);
}

static void closeAll(void) {
 int n;
 for(n = 1; n <= MAX_FILE; n++) closeFile(n);
}

/* Traduit un nom DOS : les barres inversées deviennent des barres obliques */
static void dosPath(const Str *s, char *out) {
 int i;
 for(i = 0; i < s->n && s->s[i]; i++) {
#ifdef _WIN32
  out[i] = (char)s->s[i];
#else
  out[i] = s->s[i] == '\\' ? '/' : (char)s->s[i];
#endif
 }
 out[i] = 0;
}

static int isDir(const char *p) {
 struct stat s;
 return stat(p, &s) == 0 && S_ISDIR(s.st_mode);
}

static int exists(const char *p) {
 struct stat s;
 return stat(p, &s) == 0;
}

/* Code d'erreur BASIC selon la cause d'un échec d'accès au système */
static int ioError(const char *path) {
 if(errno == ENOSPC) return 61;
 char dir[512];
 char *p;
 copyz(dir, path, sizeof dir);
 p = strrchr(dir, '/');
 if(p) *p = 0;
 if(p && dir[0] && !isDir(dir)) return 76;
 if(isDir(path)) return 75;
 if(errno == ENOENT) return 53;
 return 70;
}

/* Sous DOS les noms ne tiennent pas compte de la casse */
static void findFile(char *name, size_t size) {
 char dir[512], found[1024];
 const char *base = name;
 char *p;
 if(exists(name)) return;
 copyz(dir, name, sizeof dir);
 p = strrchr(dir, '/');
 if(p) {
  base = name + (p - dir) + 1;
  p[1] = 0;
 } else dir[0] = 0;
 DIR *d = opendir(dir[0] ? dir : ".");
 if(!d) return;
 struct dirent *e;
 while((e = readdir(d)) != NULL) {
#ifdef _WIN32
  if(!_stricmp(e->d_name, base)) {
#else
  if(!strcasecmp(e->d_name, base)) {
#endif
   snprintf(found, sizeof found, "%s%s", dir, e->d_name);
   copyz(name, found, size);
   break;
  }
 }
 closedir(d);
}

/* ----- Nombres au format Microsoft et générateur aléatoire ------------------- */

static double mbfToNum(const unsigned char *s, int n) {
 int e = s[n], i;
 double m = 0;
 if(!e) return 0;
 for(i = 0; i < n; i++) m = (m + (i == n - 1 ? (s[i] | 0x80) : s[i])) / 256;
 m = ldexp(m, e - 128);
 return s[n - 1] & 0x80 ? -m : m;
}

static void numToMbf(double x, int n, unsigned char *s) {
 int neg, e, i;
 memset(s, 0, n + 1);
 if(x == 0) return;
 neg = x < 0;
 x = frexp(fabs(x), &e);
 e += 128;
 if(e <= 0 || e >= 256) return;
 for(i = n - 1; i >= 0; i--) {
  x *= 256;
  int b = (int)x;
  x -= b;
  s[i] = (unsigned char)b;
 }
 s[n - 1] = (unsigned char)((s[n - 1] & 0x7F) | (neg ? 0x80 : 0));
 s[n] = (unsigned char)e;
}

/* Générateur aléatoire du GW-BASIC (congruentiel sur 24 bits) */
static double doRnd(double x) {
 if(x < 0) {
  float f = (float)x;
  uint32_t l;
  memcpy(&l, &f, 4);
  rndX = (l & 0xFFFF) | ((((l >> 16) & 0x7F) | ((l >> 24) & 0x80)) << 16);
 }
 if(x != 0) rndX = (uint32_t)(((uint64_t)rndX * 214013 + 2531011) % 16777216);
 return rndX / 16777216.0;
}

/* ----- Coordonnées graphiques ------------------------------------------------ */

static int sx(int x) { return x - vox; }
static int sy(int y) { return y - voy; }

static int gColor(int c) {
 static const int cga[4] = { 0, 3, 5, 15 };
 if(gMode == 1) return cga[c & 3];
 if(gMode == 2) return c ? 15 : 0;
 return c & 15;
}

static int logColor(int p) {
 int i = 0;
 while(i < 15 && gColor(i) != p) i++;
 return i;
}

static int vWid(void) { return viewOn ? vx2 - vx1 + 1 : gw; }
static int vHgt(void) { return viewOn ? vy2 - vy1 + 1 : gh; }

static int clipC(double x) {
 if(!(x > -32000)) x = -32000;
 if(x > 32000) x = 32000;
 return (int)roundI(x);
}

static int mapX(double x) {
 if(winOn) x = (x - wx1) * (vWid() - 1) / (wx2 - wx1) + vox;
 return clipC(x);
}

static int mapY(double y) {
 if(winOn) {
  double d = winScr ? y - wy1 : wy2 - y;
  y = d * (vHgt() - 1) / (wy2 - wy1) + voy;
 }
 return clipC(y);
}

static double unX(int l) {
 if(!winOn) return l;
 return (l - vox) * (wx2 - wx1) / fmax(1, vWid() - 1) + wx1;
}

static double unY(int l) {
 if(!winOn) return l;
 double v = (l - voy) * (wy2 - wy1) / fmax(1, vHgt() - 1);
 return winScr ? v + wy1 : wy2 - v;
}

static void viewRect(int *x1, int *y1, int *x2, int *y2) {
 *x1 = viewOn ? vx1 : 0;
 *y1 = viewOn ? vy1 : 0;
 *x2 = viewOn ? vx2 : gw - 1;
 *y2 = viewOn ? vy2 : gh - 1;
}

/* Les coordonnées des deux fonctions suivantes sont relatives à la fenêtre VIEW */
static void putPixel(int x, int y, int c) {
 int x1, y1, x2, y2;
 viewRect(&x1, &y1, &x2, &y2);
 x += x1;
 y += y1;
 if(x < x1 || y < y1 || x > x2 || y > y2 || x >= gw || y >= gh || x < 0 || y < 0) return;
 pix[y * gw + x] = (unsigned char)c;
 gDirty = 1;
}

static int getPixel(int x, int y) {
 x += viewOn ? vx1 : 0;
 y += viewOn ? vy1 : 0;
 if(x < 0 || y < 0 || x >= gw || y >= gh) return 0;
 return pix[y * gw + x];
}

/* ----- Divers ---------------------------------------------------------------- */

static double secs(void) {
 double t = nowSec();
 time_t s = (time_t)t;
 struct tm *d = localtime(&s);
 return d->tm_hour * 3600 + d->tm_min * 60 + d->tm_sec + floor((t - (double)s) * 100) / 100;
}

/* VARPTR : clé de 16 bits identifiant l'adresse d'une variable */
typedef struct { Ref r; int key; } VPtr;
static VPtr *vPtrs = NULL;
static int nVPtrs = 0, capVPtrs = 0;

static int ptrKey(char t, void *p) {
 int i;
 for(i = 0; i < nVPtrs; i++) if(vPtrs[i].r.p == p) return vPtrs[i].key;
 if(nVPtrs == capVPtrs) {
  VPtr *n = realloc(vPtrs, (capVPtrs + 32) * sizeof(VPtr));
  if(!n) err(7);
  vPtrs = n;
  capVPtrs += 32;
 }
 vPtrs[nVPtrs].r.t = t;
 vPtrs[nVPtrs].r.p = p;
 vPtrs[nVPtrs].key = (0x1000 + 8 * nVPtrs) & 0xFFFF;
 return vPtrs[nVPtrs++].key;
}

/* Variable désignée dans une chaîne DRAW ou PLAY par VARPTR$ ou par son nom */
static int subRef(const Str *s, int *i, Ref *r) {
 int found = 0;
 if(*i + 2 < s->n && s->s[*i] && strchr("\2\3\4\10", s->s[*i])) {
  int key = s->s[*i + 1] | (s->s[*i + 2] << 8), j;
  for(j = 0; j < nVPtrs; j++)
   if(vPtrs[j].key == key) {
    *r = vPtrs[j].r;
    found = 1;
   }
  *i += 3;
 } else {
  char k[42];
  int n = 0;
  while(*i < s->n && s->s[*i] && (isName(up(s->s[*i])) || strchr("%!#$", s->s[*i]))) {
   if(n < 40) k[n++] = (char)up(s->s[*i]);
   (*i)++;
  }
  k[n] = 0;
  if(n && isAlpha_(k[0])) {
   if(!strchr("%!#$", k[n - 1])) {
    k[n] = defT[k[0] - 'A'];
    k[n + 1] = 0;
   }
   if(findVar(k)) {
    *r = varRef(k);
    found = 1;
   }
  }
 }
 if(*i < s->n && s->s[*i] == ';') (*i)++;
 return found;
}

static int subNum(const Str *s, int *i) {
 Ref r;
 return subRef(s, i, &r) && r.t != '$' ? cint(loadNum(r)) : 0;
}

static void envGet(const Str *name, Str *out) {
 char n[256];
 int i, l;
 copyz(n, (const char *)name->s, sizeof n);
 upper(n);
 l = (int)strlen(n);
 for(i = 0; i < envCnt; i++)
  if(!strncmp(envList[i], n, l) && envList[i][l] == '=') {
   strC(out, envList[i] + l + 1);
   return;
  }
 const char *v = getenv(n);
 strC(out, v ? v : "");
}

/* ----- Évaluation des expressions -------------------------------------------- */

static double evalN(void) {
 evaluate();
 needNum();
 return vn;
}

static int evalI(void) {
 evaluate();
 return toInt();
}

static int evalB(void) {
 evaluate();
 return toByte();
}

static void evalS(Str *s) {
 evaluate();
 needStr();
 *s = vs;
}

/* Lit une constante chaîne à partir du guillemet courant */
static void quoted(Str *s) {
 int p = ++currPos;
 while(currPos < currLen && currLine[currPos] != '"') currPos++;
 strSet(s, currLine + p, currPos - p);
 if(currPos < currLen) currPos++;
}

static void dollar(void) {
 if(cur() != '$') synErr();
 currPos++;
}

/* Appels DEF FN en cours, pour restaurer les paramètres même après une erreur */
typedef struct {
 int n, lp, pos;
 Ref r[MAX_PARM];
 double num[MAX_PARM];
 Str str[MAX_PARM];
} FnFrame;
static FnFrame fnStk[MAX_FN_DEPTH];

static void popFn(void) {
 FnFrame *f = &fnStk[--fnDepth];
 while(f->n > 0) {
  f->n--;
  if(f->r[f->n].t == '$') setStrP(f->r[f->n].p, f->str[f->n].s, f->str[f->n].n);
  else storeNum(f->r[f->n], f->num[f->n]);
 }
 loadLine(f->lp);
 currPos = f->pos;
}

/* Appel d'une fonction définie par DEF FN */
static void callFn(void) {
 char k[42], at[MAX_PARM];
 double an[MAX_PARM];
 Str as[MAX_PARM];
 int na = 0, n = 0;
 Fn *fn;
 if(!isAlpha_(nextCh())) synErr();
 readName(k);
 for(fn = fnList; fn && strcmp(fn->name, k); fn = fn->next);
 if(!fn) err(18);
 if(fnDepth >= MAX_FN_DEPTH) err(7);
 if(accept('(')) {
  do {
   if(na >= MAX_PARM) synErr();
   evaluate();
   at[na] = vt;
   if(vt == '$') as[na] = vs;
   else an[na] = vn;
   na++;
  } while(accept(','));
  expect(')');
 }
 FnFrame *f = &fnStk[fnDepth++];
 f->n = 0;
 f->lp = currLinePtr;
 f->pos = currPos;
 loadLine(fn->lp);
 currPos = fn->pos;
 if(accept('(')) {
  do {
   if(n >= na) synErr();
   Ref r = getVarRef();
   if((r.t == '$') != (at[n] == '$')) err(13);
   f->r[n] = r;
   if(r.t == '$') {
    getStrP(r.p, &f->str[n]);
    f->n = n + 1;
    setStrP(r.p, as[n].s, as[n].n);
   } else {
    f->num[n] = loadNum(r);
    f->n = n + 1;
    storeNum(r, an[n]);
   }
   n++;
  } while(accept(','));
  expect(')');
 }
 if(n != na) synErr();
 expect('=');
 evaluate();
 popFn();
 char t = k[strlen(k) - 1];
 if((vt == '$') != (t == '$')) err(13);
 if(vt != '$') {
  if(t == '%') fixI(cint(vn));
  else fix(vn, t);
 }
}

/* Fonctions à un seul paramètre */
static void numericFunc(int t) {
 double x, v;
 char c, buf[48];
 unsigned char m[9];
 int i, n, code;
 long l;
 expect('(');
 if(t >= kEOF && t <= kLOF) accept('#');
 evaluate();
 expect(')');
 if(t == kLEN || t == kVAL || t == kASC || (t >= kCVI && t <= kCVD)) needStr();
 else if(t != kFRE && vt == '$') err(13);
 x = vt == '$' ? 0 : vn;
 switch(t) {
 case kSGN: fixI((x > 0) - (x < 0)); break;
 case kINT: fix(floor(x), vt); break;
 case kABS: fix(fabs(x), vt); break;
 case kSQR: if(x < 0) err(5); fix(sqrt(x), '!'); break;
 case kSIN: fix(sin(x), '!'); break;
 case kLOG: if(x <= 0) err(5); fix(log(x), '!'); break;
 case kEXP:
  if(x > 88.02969) {
   softErr(6);
   fix(MAX_NUM, '!');
  } else fix(exp(x), '!');
  break;
 case kCOS: fix(cos(x), '!'); break;
 case kTAN: fix(cos(x) == 0 ? MAX_NUM : sin(x) / cos(x), '!'); break;
 case kATN: fix(atan(x), '!'); break;
 case kFRE: fix(60000, '!'); break;
 case kINP: fixI(255); break;
 case kPOS: fixI((graphText() ? gCol : scrCol) + 1); break;
 case kLEN: fixI(vs.n); break;
 case kSTR: numToStr(x, vt, buf); setStrZ(buf); break;
 case kVAL:
  i = 0;
  if(scanNum((const char *)vs.s, &i, 1, &v, &c, &code)) {
   if(code) err(code);
   fix(v, c);
  } else fix(0, '!');
  break;
 case kASC: if(!vs.n) err(5); fixI(vs.s[0]); break;
 case kCHR: m[0] = (unsigned char)toByte(); setStr(m, 1); break;
 case kPEEK: fixI(mem[toWord(x)]); break;
 case kSPACE: n = toByte(); strRep(&vs, ' ', n); vt = '$'; break;
 case kOCT: case kHEX:
  l = roundI(x);
  if(l < -32768 || l > 65535) err(6);
  if(l < 0) l += 65536;
  sprintf(buf, t == kHEX ? "%lX" : "%lo", l);
  setStrZ(buf);
  break;
 case kLPOS: fixI(lpCol + 1); break;
 case kCINT: fixI(cint(x)); break;
 case kCSNG: fix(x, '!'); break;
 case kCDBL: fix(x, '#'); break;
 case kFIX: fix(x < 0 ? ceil(x) : floor(x), vt); break;
 case kEOF:
  n = checkFile(toInt(), ' ');
  if(files[n].mode == 'I') fixI(fEof(n) ? -1 : 0);
  else if(files[n].mode == 'R') fixI(files[n].eof ? -1 : 0);
  else fixI(0);
  break;
 case kLOC: case kLOF:
  n = checkFile(toInt(), ' ');
  if(t == kLOF) fix((double)fileLength(n), '!');
  else if(files[n].mode == 'R') fix((double)files[n].rec, '!');
  else fix((double)(files[n].cnt / 128), '!');
  break;
 case kCVI:
  if(vs.n < 2) err(5);
  i = vs.s[0] + vs.s[1] * 256;
  fixI(i > 32767 ? i - 65536 : i);
  break;
 case kCVS: if(vs.n < 4) err(5); fix(mbfToNum(vs.s, 3), '!'); break;
 case kCVD: if(vs.n < 8) err(5); fix(mbfToNum(vs.s, 7), '#'); break;
 case kMKI:
  n = toInt();
  m[0] = (unsigned char)(n & 255);
  m[1] = (unsigned char)((n >> 8) & 255);
  setStr(m, 2);
  break;
 case kMKS: numToMbf(x, 3, m); setStr(m, 4); break;
 case kMKD: numToMbf(x, 7, m); setStr(m, 8); break;
 default: synErr();
 }
}

static void evalRel(void);

/* Fonctions prédéfinies */
static void evalFunc(int t) {
 Str s, f;
 double x, y;
 int n, i, k;
 switch(t) {
 case kFN: callFn(); break;
 case kNOT:
  evalRel();
  fixI(~toInt());
  break;
 case kERL: fix(errLin, '!'); break;
 case kERR: fixI(errNum); break;
 case kCSRLIN: fixI(graphText() ? gRow + 1 : scrRow); break;
 case kINKEY: inkey(&s); setStr(s.s, s.n); break;
 case kTIMER: fix(secs(), '!'); break;
 case kPMAP:
  expect('(');
  x = evalN();
  expect(',');
  n = evalI();
  expect(')');
  if(n == 0) fixI(mapX(x));
  else if(n == 1) fixI(mapY(x));
  else if(n == 2) fix(unX(clipC(x)), '!');
  else if(n == 3) fix(unY(clipC(x)), '!');
  else err(5);
  break;
 case kDATE: case kTIME: {
  time_t now = time(NULL);
  char buf[32];
  strftime(buf, sizeof buf, t == kDATE ? "%m-%d-%Y" : "%H:%M:%S", localtime(&now));
  setStrZ(buf);
  break;
 }
 case kERDEV:
  if(cur() == '$') {
   currPos++;
   setStrZ("");
  } else fixI(0);
  break;
 case kENVIRON:
  dollar();
  expect('(');
  evaluate();
  expect(')');
  if(vt == '$') {
   envGet(&vs, &s);
   setStr(s.s, s.n);
  } else {
   n = toInt();
   for(i = 0; ENVIRONMENT[i]; i++);
   setStrZ(n >= 1 && n <= i ? ENVIRONMENT[n - 1] : "");
  }
  break;
 case kINPUT: /* INPUT$(n[,#f]) */
  dollar();
  expect('(');
  n = evalB();
  if(!n) err(5);
  k = 0;
  if(accept(',')) {
   accept('#');
   k = checkFile(evalI(), 'I');
  }
  expect(')');
  for(i = 0; i < n; i++) {
   if(k) {
    if(fEof(k)) err(62);
    s.s[i] = (unsigned char)fGet(k);
   } else s.s[i] = (unsigned char)getKey();
  }
  setStr(s.s, n);
  break;
 case kSTRING:
  expect('(');
  n = evalB();
  expect(',');
  evaluate();
  if(vt == '$') {
   if(!vs.n) err(5);
   i = vs.s[0];
  } else i = toByte();
  expect(')');
  strRep(&vs, i, n);
  vt = '$';
  break;
 case kINSTR:
  expect('(');
  evaluate();
  n = 1;
  if(vt != '$') {
   n = toInt();
   if(n < 1 || n > 255) err(5);
   expect(',');
   evaluate();
   needStr();
  }
  s = vs;
  expect(',');
  evalS(&f);
  expect(')');
  k = 0;
  if(n <= s.n) {
   if(!f.n) k = n;
   else
    for(i = n - 1; i + f.n <= s.n && !k; i++)
     if(!memcmp(s.s + i, f.s, f.n)) k = i + 1;
  }
  fixI(k);
  break;
 case kLEFT: case kRIGHT: case kMID:
  expect('(');
  evalS(&s);
  expect(',');
  n = evalB();
  i = 255;
  if(t == kMID) {
   if(!n) err(5);
   if(accept(',')) i = evalB();
  }
  expect(')');
  if(t == kLEFT) setStr(s.s, n < s.n ? n : s.n);
  else if(t == kRIGHT) {
   if(n >= s.n) setStr(s.s, s.n);
   else setStr(s.s + s.n - n, n);
  } else {
   if(n > s.n) setStr("", 0);
   else setStr(s.s + n - 1, i < s.n - n + 1 ? i : s.n - n + 1);
  }
  break;
 case kRND:
  x = 1;
  if(accept('(')) {
   x = evalN();
   expect(')');
  }
  fix(doRnd(x), '!');
  break;
 case kPOINT:
  expect('(');
  x = evalN();
  if(accept(',')) {
   y = evalN();
   expect(')');
   if(!inGraph) err(5);
   i = sx(mapX(x));
   n = sy(mapY(y));
   if(i < 0 || n < 0 || i >= gw || n >= gh) fixI(-1);
   else fixI(logColor(getPixel(i, n)));
  } else {
   expect(')');
   switch(roundI(x)) {
    case 0: fixI(glx); break;
    case 1: fixI(gly); break;
    case 2: fix(unX(glx), '!'); break;
    case 3: fix(unY(gly), '!'); break;
    default: err(5);
   }
  }
  break;
 case kSCREEN: /* SCREEN(ligne,colonne[,z]) */
  expect('(');
  n = evalI();
  expect(',');
  k = evalI();
  i = 0;
  if(accept(',')) i = evalI();
  expect(')');
  if(n < 1 || n > 25 || k < 1 || k > scrW) err(5);
  fixI(i ? 7 : 32);
  break;
 case kVARPTR: {
  int str = cur() == '$';
  if(str) currPos++;
  expect('(');
  if(!str && accept('#')) {
   n = checkFile(evalI(), ' ');
   expect(')');
   fix(ptrKey('!', &files[n]), '!');
   break;
  }
  Ref r = getVarRef();
  expect(')');
  k = ptrKey(r.t, r.p);
  if(!str) fix(k, '!');
  else {
   unsigned char d[3];
   d[0] = r.t == '%' ? 2 : r.t == '$' ? 3 : r.t == '!' ? 4 : 8;
   d[1] = (unsigned char)(k & 255);
   d[2] = (unsigned char)(k >> 8);
   setStr(d, 3);
  }
  break;
 }
 case kUSR:
  if(isDig(cur())) currPos++;
  expect('(');
  evaluate();
  expect(')');
  err(5); /* Pas de langage machine */
  break;
 case kIOCTL:
  if(cur() == '$') currPos++;
  expect('(');
  accept('#');
  checkFile(evalI(), ' ');
  expect(')');
  err(5);
  break;
 case kLTRIM: case kRTRIM: case kTRIM:
  expect('(');
  evalS(&s);
  expect(')');
  i = 0;
  n = s.n;
  if(t != kRTRIM) while(i < n && (s.s[i] == ' ' || s.s[i] == '\t')) i++;
  if(t != kLTRIM) while(n > i && (s.s[n - 1] == ' ' || s.s[n - 1] == '\t')) n--;
  setStr(s.s + i, n - i);
  break;
 case kPLAY: case kPEN: case kSTICK: case kSTRIG: case kEXTERR:
  expect('(');
  n = evalI();
  expect(')');
  if(n < 0 || (t == kSTICK && n > 3) || (t == kSTRIG && n > 7) || (t == kEXTERR && n > 3)) err(5);
  fixI(0);
  break;
 default:
  if((t >= kSGN && t <= kSGN + 3) || (t >= kSIN && t <= kCINT + 3) || (t >= kEOF && t <= kLOF) ||
     (t >= kCVI && t <= kMKD)) numericFunc(t);
  else synErr();
 }
}

static double doPow(double x, double y) {
 double t, r;
 int neg = 0;
 if(y == 0) return 1;
 if(x == 0) {
  if(y > 0) return 0;
  softErr(11);
  return MAX_NUM;
 }
 if(x < 0) {
  if(floor(y) != y) err(5);
  x = -x;
  neg = fmod(fabs(y), 2) != 0;
 }
 t = y * log(x);
 if(t > 88.03) {
  softErr(6);
  r = MAX_NUM;
 } else if(t < -104) r = 0;
 else if(floor(y) == y && fabs(y) <= 64) {
  int n = (int)fabs(y);
  double b = x;
  r = 1;
  while(n > 0) {
   if(n & 1) r *= b;
   b *= b;
   n >>= 1;
  }
  if(y < 0) r = 1 / r;
 } else r = exp(t);
 return neg ? -r : r;
}

static void evalPrimary(void) {
 int c = nextCh(), code;
 if(isDig(c) || c == '.' || c == '&') {
  double x;
  char t;
  if(!scanNum(currLine, &currPos, 0, &x, &t, &code)) synErr();
  if(code) err(code);
  vn = x;
  vt = t;
 } else if(c == '"') {
  quoted(&vs);
  vt = '$';
 } else if(c == '(') {
  currPos++;
  evaluate();
  expect(')');
 } else if(isAlpha_(c)) loadRef(getVarRef());
 else if(c >= 0x81) {
  int t = tokAt(currPos);
  skipTok();
  evalFunc(t);
 } else if(c == 0 || c == ':') err(22);
 else synErr();
}

static void evalNeg(void);

static void evalPow(void) {
 evalPrimary();
 while(nextCh() == '^') {
  currPos++;
  needNum();
  double l = vn;
  char lt = vt;
  int c = nextCh();
  if(c == '-' || c == '+') evalNeg();
  else evalPrimary();
  needNum();
  char t = maxT(lt, vt) == '#' ? '#' : '!';
  fix(doPow(l, vn), t);
 }
}

static void evalNeg(void) {
 int c = nextCh();
 if(c == '-' || c == '+') {
  if(++evDepth > 100) err(7);
  currPos++;
  evalNeg();
  if(c == '-') {
   needNum();
   fix(-vn, vt);
  }
  evDepth--;
 } else evalPow();
}

static void evalMul(void) {
 evalNeg();
 for(;;) {
  int c = nextCh();
  if(c != '*' && c != '/') return;
  currPos++;
  needNum();
  double l = vn;
  char lt = vt;
  evalNeg();
  needNum();
  if(c == '*') fix(l * vn, maxT(lt, vt));
  else {
   lt = maxT(lt, vt) == '#' ? '#' : '!';
   if(vn == 0) {
    softErr(11);
    fix(l < 0 ? -MAX_NUM : MAX_NUM, lt);
   } else fix(l / vn, lt);
  }
 }
}

static void intResult(int a, int b, int isMod) {
 if(b == 0) {
  softErr(11);
  fixI(a < 0 ? -32768 : 32767);
 } else fixI(isMod ? a % b : a / b);
}

static void evalIntDiv(void) {
 evalMul();
 while(nextCh() == '\\') {
  currPos++;
  int a = toInt();
  evalMul();
  intResult(a, toInt(), 0);
 }
}

static void evalMod(void) {
 evalIntDiv();
 while(acceptTok(kMOD)) {
  int a = toInt();
  evalIntDiv();
  intResult(a, toInt(), 1);
 }
}

static void evalAdd(void) {
 evalMod();
 for(;;) {
  int c = nextCh();
  if(c != '+' && c != '-') return;
  currPos++;
  if(vt == '$') {
   if(c == '-') err(13);
   Str l = vs;
   evalMod();
   needStr();
   if(l.n + vs.n > 255) err(15);
   memcpy(l.s + l.n, vs.s, vs.n);
   setStr(l.s, l.n + vs.n);
  } else {
   double l = vn;
   char lt = vt;
   evalMod();
   needNum();
   fix(c == '+' ? l + vn : l - vn, maxT(lt, vt));
  }
 }
}

/* Opérateurs relationnels : = <> >< < > <= =< >= => */
static void evalRel(void) {
 evalAdd();
 for(;;) {
  int op = 0, d;
  for(;;) {
   int c = nextCh();
   if(c == '<') op |= 1;
   else if(c == '=') op |= 2;
   else if(c == '>') op |= 4;
   else break;
   currPos++;
  }
  if(!op) return;
  if(vt == '$') {
   Str l = vs;
   evalAdd();
   needStr();
   d = memcmp(l.s, vs.s, l.n < vs.n ? l.n : vs.n);
   if(!d) d = l.n - vs.n;
  } else {
   double l = vn;
   evalAdd();
   needNum();
   d = (l > vn) - (l < vn);
  }
  fixI((op & (d < 0 ? 1 : d == 0 ? 2 : 4)) ? -1 : 0);
 }
}

/* AND, OR, XOR, EQV et IMP (NOT est traité comme opérande) */
static void evalLog(int lev) {
 static const int ops[5] = { kIMP, kEQV, kXOR, kOR, kAND };
 if(lev == 4) evalRel();
 else evalLog(lev + 1);
 while(acceptTok(ops[lev])) {
  int a = toInt(), b;
  if(lev == 4) evalRel();
  else evalLog(lev + 1);
  b = toInt();
  switch(lev) {
   case 0: a = (~a) | b; break;
   case 1: a = ~(a ^ b); break;
   case 2: a ^= b; break;
   case 3: a |= b; break;
   default: a &= b;
  }
  fixI((int16_t)a);
 }
}

static void evaluate(void) {
 if(++evDepth > 30) err(7);
 evalLog(0);
 evDepth--;
}

/* ----- Sauts ----------------------------------------------------------------- */

static void gotoIdx(int i) {
 if(i < 1 || i > nLines) err(8);
 loadLine(i);
 currPos = 0;
 jumped = 1;
 if(tron) {
  char b[16];
  sprintf(b, "[%d]", prog[i - 1].num);
  outS(b);
 }
}

static void jumpTo(int n) {
 int i;
 if(!findLine(n, &i)) err(8);
 gotoIdx(i);
}

static void doBreak(int p) {
 if(currLinePtr > 0 && currLinePtr <= nLines) {
  char b[64];
  sprintf(b, MSG_BREAK MSG_AT_LINE "%d", prog[currLinePtr - 1].num);
  screenMsg(b);
  contOk = 1;
  contPtr = currLinePtr;
  contPos = p;
  contJump = 1;
 } else screenMsg(MSG_BREAK);
 stopExec = 1;
}

/* ----- PRINT, PRINT USING et WRITE ------------------------------------------- */

/* Format numérique de PRINT USING. b et a : chiffres avant et après le point.
   fl : 1 = + devant, 2 = $, 4 = *, 8 = virgules, 16 = ^^^^, 32 = + derrière,
   64 = - derrière. */
static void fmtNum(double x, int b, int a, int fl, char *out) {
 int neg = x < 0, i = a > 0 ? a : 0, e = 0, dg = 0, w, l;
 char s[512], t[600], sign[2] = "", *p;
 if(b > 24) b = 24;
 if(i > 24) i = 24;
 x = fabs(x);
 w = b + a + 1 + ((fl & 2) ? 1 : 0) + ((fl & 97) ? 1 : 0);
 if(fl & 16) {
  w += 4;
  dg = b;
  if(!(fl & 97)) dg--;
  if(x != 0) {
   double m;
   e = (int)(log(x) / log(10)) - dg + 1;
   m = x / pow(10, e);
   while(m >= pow(10, dg)) { m /= 10; e++; }
   while(m < pow(10, dg - 1) && dg > 0) { m *= 10; e--; }
   m = floor(m * pow(10, i) + 0.5) / pow(10, i);
   if(m >= pow(10, dg)) { m /= 10; e++; }
   x = m;
  }
 }
 sprintf(s, "%.*f", i, x);
 if(a < 0 && (p = strchr(s, '.')) != NULL) *p = 0;
 if((b == 0 || ((fl & 16) && dg == 0)) && !strncmp(s, "0.", 2)) memmove(s, s + 1, strlen(s));
 if(fl & 8) {
  int n = (int)strcspn(s, "."), j, m = 0;
  for(j = 0; j < n; j++) {
   if(j && (n - j) % 3 == 0) t[m++] = ',';
   t[m++] = s[j];
  }
  strcpy(t + m, s + n);
  strcpy(s, t);
 }
 if(fl & 16) sprintf(s + strlen(s), "E%c%02d", e < 0 ? '-' : '+', abs(e));
 if(neg) sign[0] = '-';
 else if(fl & 33) sign[0] = '+';
 else if(fl & 64) sign[0] = ' ';
 if(fl & 96) snprintf(t, sizeof t, "%s%s%s", (fl & 2) ? "$" : "", s, sign);
 else snprintf(t, sizeof t, "%s%s%s", sign, (fl & 2) ? "$" : "", s);
 l = (int)strlen(t);
 if(l > w) sprintf(out, "%%%.250s", t);
 else {
  memset(out, (fl & 4) ? '*' : ' ', w - l);
  strcpy(out + w - l, t);
 }
}

/* Indique si un champ de format commence à la position j ; pour un champ \ \,
   *q reçoit la position de la barre finale. */
static int fieldAt(const Str *f, int j, int *q) {
 int c = f->s[j < f->n ? j : f->n], n = j + 1 < f->n ? f->s[j + 1] : 0;
 switch(c) {
  case '!': case '&': case '#': return 1;
  case '\\': {
   int p = j + 1;
   while(f->s[p] == ' ' && p < f->n) p++;
   if(q) *q = p;
   return p < f->n && f->s[p] == '\\';
  }
  case '.': return n == '#';
  case '+': return n && strchr("#.$*", n) != NULL;
  case '$': return n == '$';
  case '*': return n == '*';
  default: return 0;
 }
}

/* Affiche le texte littéral jusqu'au champ suivant */
static void usingLiteral(const Str *f, int *p, int wrap) {
 unsigned char b[600];
 int n = 0;
 for(;;) {
  if(*p >= f->n) {
   if(!wrap) break;
   *p = 0;
  }
  if(fieldAt(f, *p, NULL)) break;
  if(f->s[*p] == '_' && *p < f->n - 1) (*p)++;
  if(n < (int)sizeof b) b[n++] = f->s[*p];
  (*p)++;
 }
 outB(b, n);
}

static void doUsing(void) {
 Str f;
 int p, q = 0, any = 0, noNL = 0;
 evalS(&f);
 if(!(accept(';') || accept(','))) synErr();
 for(p = 0; p < f.n; p++) if(fieldAt(&f, p, NULL)) any = 1;
 if(!any) err(5);
 p = 0;
 for(;;) {
  usingLiteral(&f, &p, 1);
  evaluate();
  int c = f.s[p];
  if(c == '!' || c == '&' || c == '\\') {
   needStr();
   if(c == '!') {
    outB(vs.n ? (char *)vs.s : " ", 1);
    p++;
   } else if(c == '&') {
    outB(vs.s, vs.n);
    p++;
   } else {
    int b;
    fieldAt(&f, p, &q);
    b = q - p + 1;
    outB(vs.s, b < vs.n ? b : vs.n);
    if(b > vs.n) outSpaces(b - vs.n);
    p = q + 1;
   }
  } else {
   int fl = 0, b = 0, a = -1;
   char out[600];
   needNum();
   if(f.s[p] == '+') { fl = 1; p++; }
   if(!strncmp((char *)f.s + p, "**$", 3)) { fl |= 6; b = 2; p += 3; }
   else if(!strncmp((char *)f.s + p, "**", 2)) { fl |= 4; b = 2; p += 2; }
   else if(!strncmp((char *)f.s + p, "$$", 2)) { fl |= 2; b = 1; p += 2; }
   while(p < f.n && (f.s[p] == '#' || f.s[p] == ',')) {
    if(f.s[p] == ',') fl |= 8;
    b++;
    p++;
   }
   if(p < f.n && f.s[p] == '.') {
    a = 0;
    p++;
    while(p < f.n && f.s[p] == '#') { a++; p++; }
   }
   if(!strncmp((char *)f.s + p, "^^^^", 4)) { fl |= 16; p += 4; }
   if(!(fl & 1)) {
    if(p < f.n && f.s[p] == '+') { fl |= 32; p++; }
    else if(p < f.n && f.s[p] == '-') { fl |= 64; p++; }
   }
   fmtNum(vn, b, a, fl, out);
   outS(out);
  }
  if(accept(';') || accept(',')) {
   if(endOfStmt()) { noNL = 1; break; }
  } else {
   if(!endOfStmt()) synErr();
   usingLiteral(&f, &p, 0);
   break;
  }
 }
 if(!noNL) outLn();
}

/* Traite le « #n, » facultatif de PRINT et WRITE */
static void fileTarget(void) {
 int n = checkFile(evalI(), 'O');
 outF = n;
 if(!accept(',') && !endOfStmt()) synErr();
}

static void doPrint(int dev) {
 int noNL = 0, w, p;
 outF = dev;
 if(dev == 0 && accept('#')) fileTarget();
 if(acceptTok(kUSING)) {
  doUsing();
  return;
 }
 w = outWidth();
 while(!endOfStmt()) {
  int c = nextCh(), n = tokAt(currPos);
  noNL = 1;
  if(c == ';') currPos++;
  else if(c == ',') {
   currPos++;
   p = outCol();
   if(w < 255 && p >= w - w % 14 - 14) outLn();
   else outSpaces(14 - p % 14);
  } else if(n == kTAB || n == kSPC) {
   int col;
   skipTok();
   p = evalI();
   expect(')');
   if(p < 0) p = 0;
   if(n == kTAB && p > 0) p--;
   if(w < 255) p %= w;
   if(n == kSPC) outSpaces(p);
   else {
    col = outCol();
    if(p > col) outSpaces(p - col);
    else if(p < col) {
     outLn();
     outSpaces(p);
    }
   }
  } else {
   unsigned char s[260];
   int len;
   noNL = 0;
   evaluate();
   if(vt == '$') {
    len = vs.n;
    memcpy(s, vs.s, len);
   } else {
    char b[64];
    numToStr(vn, vt, b);
    len = (int)strlen(b);
    p = outCol() + len;
    if(nextCh() != ',' || (w < 255 && p >= w - w % 14 - 14) || (p + 1) % 14 != 0) {
     strcpy(b + len, " ");
     len++;
    }
    memcpy(s, b, len);
   }
   p = outCol();
   if(w < 255 && p > 0 && p + len > w) outLn();
   outB(s, len);
  }
 }
 if(!noNL) outLn();
}

static void doWrite(void) {
 outF = 0;
 if(accept('#')) fileTarget();
 while(!endOfStmt()) {
  evaluate();
  if(vt == '$') {
   Str s = vs;
   outS("\"");
   outB(s.s, s.n);
   outS("\"");
  } else {
   char b[64], *q = b;
   numToStr(vn, vt, b);
   while(*q == ' ') q++;
   outS(q);
  }
  if(accept(',') || accept(';')) outS(",");
  else break;
 }
 outLn();
}

/* ----- INPUT, LINE INPUT, DATA, READ et RESTORE ------------------------------ */

static void fileInput(int isLine) {
 int n = checkFile(evalI(), 'I');
 expect(',');
 do {
  Ref r = getVarRef();
  char s[256];
  int len = 0, c;
#define ADD(ch) do { if(len < 255) s[len++] = (char)(ch); } while(0)
  if(fEof(n)) err(62);
  c = fGet(n);
  if(isLine) {
   while(c != '\r' && c != '\n' && c != EOFC) { ADD(c); c = fGet(n); }
  } else {
   while(c == ' ' || c == '\r' || c == '\n') c = fGet(n);
   if(c == EOFC) err(62);
   if(c == '"' && r.t == '$') {
    c = fGet(n);
    while(c != '"' && c != EOFC) { ADD(c); c = fGet(n); }
    c = fGet(n);
    while(c == ' ') c = fGet(n);
   } else {
    while(c != ',' && c != '\r' && c != '\n' && c != EOFC && (r.t == '$' || c != ' ')) {
     ADD(c);
     c = fGet(n);
    }
    if(r.t == '$') while(len && (s[len - 1] == ' ' || s[len - 1] == '\t')) len--;
    else while(c == ' ') c = fGet(n);
   }
   /* Le caractère lu en trop sera relu */
   if(c != ',' && c != '\r' && c != '\n' && c != EOFC) files[n].look = c;
  }
  if(c == '\r' && fPeek(n) == '\n') fGet(n);
#undef ADD
  s[len] = 0;
  if(r.t == '$') setStr(s, len);
  else {
   int p = 0, code;
   double x;
   char t;
   if(scanNum(s, &p, 1, &x, &t, &code)) {
    if(code) err(code);
    fix(x, t);
   } else fix(0, '!');
  }
  storeVal(r);
 } while(!isLine && accept(','));
}

static void doInput(int isLine) {
 Str prompt;
 int varPos;
 if(accept('#')) {
  fileInput(isLine);
  return;
 }
 accept(';');
 strC(&prompt, "");
 if(nextCh() == '"') {
  quoted(&prompt);
  if(accept(';')) {
   if(!isLine && prompt.n < 254) {
    memcpy(prompt.s + prompt.n, "? ", 3);
    prompt.n += 2;
   }
  } else if(!accept(',')) synErr();
 } else if(!isLine) strC(&prompt, "? ");
 varPos = currPos;
 for(;;) {
  char ln[256] = "";
  int ok = 1, pass, len, p;
  outF = 0;
  outB(prompt.s, prompt.n);
  if(!editLine(ln)) {
   outLn();
   doBreak(stmtPos);
   return;
  }
  if(isLine) {
   Ref r = getVarRef();
   setStr(ln, (int)strlen(ln));
   storeVal(r);
   return;
  }
  len = (int)strlen(ln);
  /* Une première passe vérifie la saisie, la seconde range les valeurs */
  for(pass = 0; pass < 2 && ok; pass++) {
   currPos = varPos;
   p = 0;
   do {
    Ref r = getVarRef();
    while(p < len && ln[p] == ' ') p++;
    if(r.t == '$') {
     int start, end;
     if(p < len && ln[p] == '"') {
      start = ++p;
      while(p < len && ln[p] != '"') p++;
      end = p;
      if(p < len) p++;
      while(p < len && ln[p] == ' ') p++;
     } else {
      start = p;
      while(p < len && ln[p] != ',') p++;
      end = p;
      while(end > start && (ln[end - 1] == ' ' || ln[end - 1] == '\t')) end--;
     }
     setStr(ln + start, end - start);
    } else {
     vn = 0;
     vt = '!';
     if(p < len && ln[p] != ',') {
      double x;
      char t;
      int code;
      ok = scanNum(ln, &p, 1, &x, &t, &code) && !code;
      vn = x;
      vt = t;
     }
     while(p < len && ln[p] == ' ') p++;
     if(r.t == '%' && (vn < -32768 || vn > 32767)) ok = 0;
    }
    if(!ok) break;
    if(pass == 1) storeVal(r);
    if(accept(',')) {
     if(p < len && ln[p] == ',') p++;
     else ok = 0;
    } else {
     if(p < len) ok = 0;
     break;
    }
   } while(ok);
  }
  if(ok) return;
  outS("?Recommencez depuis le début");
  outLn();
 }
}

/* Lit la prochaine donnée d'un DATA ; retourne 0 s'il n'y en a plus. */
static int nextData(Str *v) {
 while(dataPtr <= nLines) {
  const char *s = prog[dataPtr - 1].text;
  int len = (int)strlen(s), p = dataPos, q, end;
  if(!dataIn) {
   while(p < len) {
    int c = (unsigned char)s[p];
    if(c == '"') {
     do p++; while(p < len && s[p] != '"');
     p++;
    } else if(c == '\'' || c == 0x80 + kREM) p = len;
    else if(c == 0x80 + kDATA) {
     dataIn = 1;
     p++;
     break;
    } else p += c == 0xFF ? 2 : 1;
   }
   if(!dataIn) {
    dataPtr++;
    dataPos = 0;
    continue;
   }
  }
  while(p < len && s[p] == ' ') p++;
  if(p < len && s[p] == '"') {
   q = ++p;
   while(p < len && s[p] != '"') p++;
   strSet(v, s + q, p - q);
   while(p < len && s[p] != ',' && s[p] != ':') p++;
  } else {
   q = p < len ? p : len;
   p = q;
   while(p < len && s[p] != ',' && s[p] != ':') p++;
   for(end = p; end > q && (s[end - 1] == ' ' || s[end - 1] == '\t'); end--);
   strSet(v, s + q, end - q);
  }
  if(p < len && s[p] == ',') p++;
  else dataIn = 0;
  dataPos = p;
  dataLine = prog[dataPtr - 1].num;
  return 1;
 }
 return 0;
}

static void doRead(void) {
 do {
  Ref r = getVarRef();
  Str v;
  if(!nextData(&v)) err(4);
  if(r.t == '$') setStr(v.s, v.n);
  else {
   vn = 0;
   vt = '!';
   if(v.n) {
    int p = 0, code;
    double x;
    char t;
    if(!scanNum((char *)v.s, &p, 1, &x, &t, &code) || p < v.n) {
     forceLine = dataLine;
     synErr();
    }
    if(code) err(code);
    vn = x;
    vt = t;
   }
  }
  storeVal(r);
 } while(accept(','));
}

static void resetData(void) {
 dataPtr = 1;
 dataPos = 0;
 dataIn = 0;
}

static void doRestore(void) {
 resetData();
 if(isDigitNext()) {
  int i;
  if(!findLine(parseLineNum(), &i)) err(8);
  dataPtr = i;
 }
}

/* ----- OPEN, CLOSE, FIELD, GET, PUT, LSET et RSET ---------------------------- */

static void doOpen(void) {
 Str name;
 char m = ' ', path[1024], w[16];
 int n, rl = 128;
 FILE *h = NULL;
 evalS(&name);
 if(acceptTok(kFOR)) {
  if(acceptTok(kINPUT)) m = 'I';
  else {
   readWord(w, sizeof w);
   if(!strcmp(w, "OUTPUT")) m = 'O';
   else if(!strcmp(w, "APPEND")) m = 'A';
   else if(!strcmp(w, "RANDOM")) m = 'R';
   else synErr();
  }
  if(!acceptWord("AS")) synErr();
  accept('#');
  n = evalI();
  if(acceptTok(kLEN)) {
   expect('=');
   rl = evalI();
  }
 } else {
  if(name.n) m = (char)up(name.s[0]);
  expect(',');
  accept('#');
  n = evalI();
  expect(',');
  evalS(&name);
  if(accept(',')) rl = evalI();
 }
 if(n < 1 || n > MAX_FILE) err(52);
 if(files[n].h) err(55);
 if(rl < 1 || rl > 32767) err(5);
 if(!strchr("IOAR", m) || !m) err(54);
 dosPath(&name, path);
 if(!path[0]) err(64);
 if(m == 'I' || m == 'R') findFile(path, sizeof path);
 if(isDir(path)) err(75);
 unsigned char *buf = alloc(rl);
 errno = 0;
 if(m == 'R') {
  h = fopen(path, "r+b");
  if(!h && errno == ENOENT) h = fopen(path, "w+b");
 } else h = fopen(path, m == 'I' ? "rb" : m == 'O' ? "wb" : "ab");
 if(!h) {
  free(buf);
  err(ioError(path));
 }
 memset(&files[n], 0, sizeof files[n]);
 files[n].h = h;
 files[n].mode = m;
 files[n].look = -1;
 files[n].reclen = rl;
 files[n].buf = buf;
}

static void doClose(void) {
 if(endOfStmt()) {
  closeAll();
  return;
 }
 do {
  accept('#');
  int n = evalI();
  if(n < 1 || n > MAX_FILE) err(52);
  closeFile(n);
 } while(accept(','));
}

static void syncFields(int n) {
 int i;
 for(i = 0; i < nFields; i++)
  if(fields[i].f == n) setStrP(fields[i].p, files[n].buf + fields[i].ofs, fields[i].len);
}

static void doField(void) {
 int n, o = 0;
 accept('#');
 n = checkFile(evalI(), 'R');
 while(accept(',')) {
  int w = evalB();
  if(!acceptWord("AS")) synErr();
  Ref r = getVarRef();
  if(r.t != '$') err(13);
  if(o + w > files[n].reclen) err(50);
  dropFields(0, r.p);
  if(nFields >= MAX_FIELD) err(7);
  fields[nFields].f = n;
  fields[nFields].ofs = o;
  fields[nFields].len = w;
  fields[nFields++].p = r.p;
  o += w;
 }
 syncFields(n);
}

static void doFileGetPut(int isPut) {
 int n;
 double rec;
 accept('#');
 n = checkFile(evalI(), 'R');
 File *f = &files[n];
 rec = (double)f->rec + 1;
 if(accept(',')) rec = floor(evalN());
 if(rec < 1 || rec > 16777215) err(63);
 if(fseek(f->h, ((long)rec - 1) * f->reclen, SEEK_SET)) err(63);
 if(isPut) {
  if(fwrite(f->buf, 1, f->reclen, f->h) != (size_t)f->reclen) err(57);
  fflush(f->h);
 } else {
  size_t got = fread(f->buf, 1, f->reclen, f->h);
  f->eof = got < (size_t)f->reclen;
  memset(f->buf + got, 0, f->reclen - got);
  syncFields(n);
 }
 f->rec = (long)rec;
}

static void doLRSet(int isR) {
 Ref r = getVarRef();
 Str v, s, old;
 int i, l, fd = -1;
 if(r.t != '$') err(13);
 expect('=');
 evalS(&v);
 for(i = 0; i < nFields; i++) if(fields[i].p == r.p) fd = i;
 getStrP(r.p, &old);
 l = fd >= 0 ? fields[fd].len : old.n;
 if(v.n > l) v.n = l;
 strRep(&s, ' ', l);
 memcpy(s.s + (isR ? l - v.n : 0), v.s, v.n);
 if(fd >= 0) memcpy(files[fields[fd].f].buf + fields[fd].ofs, s.s, l);
 setStrP(r.p, s.s, l);
}

/* ----- BSAVE, BLOAD, CALL et WAIT -------------------------------------------- */

static void doBSaveLoad(int isLoad) {
 Str name;
 char path[1024];
 int o = 0, l = 0, hasO, i;
 evalS(&name);
 hasO = accept(',');
 if(hasO) o = toWord(evalN());
 if(!isLoad) {
  expect(',');
  l = toWord(evalN());
 }
 dosPath(&name, path);
 errno = 0;
 if(isLoad) {
  unsigned char h[7];
  findFile(path, sizeof path);
  FILE *f = isDir(path) ? NULL : fopen(path, "rb");
  if(!f) err(ioError(path));
  if(fread(h, 1, 7, f) != 7 || h[0] != 0xFD) {
   fclose(f);
   err(54);
  }
  if(!hasO) o = h[3] | (h[4] << 8);
  l = h[5] | (h[6] << 8);
  for(i = 0; i < l; i++) {
   int c = fgetc(f);
   if(c == EOF) break;
   mem[(o + i) & 0xFFFF] = (unsigned char)c;
  }
  fclose(f);
 } else {
  unsigned char h[7] = { 0xFD, (unsigned char)defSeg, (unsigned char)(defSeg >> 8),
                         (unsigned char)o, (unsigned char)(o >> 8),
                         (unsigned char)l, (unsigned char)(l >> 8) };
  FILE *f = fopen(path, "wb");
  if(!f) err(ioError(path));
  fwrite(h, 1, 7, f);
  for(i = 0; i < l; i++) fputc(mem[(o + i) & 0xFFFF], f);
  fclose(f);
 }
}

static void doCall(void) {
 char k[42];
 if(!isAlpha_(nextCh())) synErr();
 readName(k);
 if(k[strlen(k) - 1] == '$' && findVar(k)) err(13);
 if(accept('(')) {
  do getVarRef(); while(accept(','));
  expect(')');
 }
 err(5); /* Pas de langage machine */
}

static void doWait(void) {
 evalN();
 expect(',');
 evalB();
 if(accept(',')) evalB();
}

/* ----- Affectations et déclarations ------------------------------------------ */

static void doLet(void) {
 Ref r = getVarRef();
 expect('=');
 evaluate();
 storeVal(r);
}

static void doMidStmt(void) {
 Str s, v;
 int n, m = 255;
 expect('(');
 Ref r = getVarRef();
 if(r.t != '$') err(13);
 expect(',');
 n = evalB();
 if(accept(',')) m = evalB();
 expect(')');
 expect('=');
 evalS(&s);
 getStrP(r.p, &v);
 if(n == 0 || n > v.n) err(5);
 if(m > s.n) m = s.n;
 if(m > v.n - n + 1) m = v.n - n + 1;
 memcpy(v.s + n - 1, s.s, m);
 setStrP(r.p, v.s, v.n);
}

static void doDim(void) {
 do {
  char k[42];
  int d[MAX_DIM], n = 0;
  if(!isAlpha_(nextCh())) synErr();
  readName(k);
  if(!(accept('(') || accept('['))) synErr();
  do {
   if(n >= MAX_DIM) err(9);
   d[n++] = evalI();
  } while(accept(','));
  if(!(accept(')') || accept(']'))) synErr();
  if(findArr(k)) err(10);
  makeArr(k, n, d);
 } while(accept(','));
}

/* Oublie les références vers la zone mémoire [p, p+size[ avant sa libération */
static void dropRefs(const unsigned char *p, long size) {
 int i, j;
#define INSIDE(q) ((const unsigned char *)(q) >= p && (const unsigned char *)(q) < p + size)
 for(i = j = 0; i < forSP; i++) if(!INSIDE(forStk[i].r.p)) forStk[j++] = forStk[i];
 forSP = j;
 for(i = j = 0; i < nFields; i++) if(!INSIDE(fields[i].p)) fields[j++] = fields[i];
 nFields = j;
 for(i = j = 0; i < nVPtrs; i++) if(!INSIDE(vPtrs[i].r.p)) vPtrs[j++] = vPtrs[i];
 nVPtrs = j;
#undef INSIDE
}

static void freeArr(Arr *a) {
 Arr **q;
 long i;
 for(q = &arrList; *q != a; q = &(*q)->next);
 *q = a->next;
 dropRefs(a->data, a->size);
 if(a->name[strlen(a->name) - 1] == '$') {
  BStr **s = (BStr **)a->data;
  for(i = 0; i < a->count; i++) free(s[i]);
 }
 free(a->data);
 free(a);
}

static void freeVar(Var *v) {
 Var **q;
 for(q = &varList; *q != v; q = &(*q)->next);
 *q = v->next;
 dropRefs((unsigned char *)&v->v, sizeof v->v);
 if(v->name[strlen(v->name) - 1] == '$') free(v->v.s);
 free(v);
}

static void freeFns(void) {
 while(fnList) {
  Fn *f = fnList;
  fnList = f->next;
  free(f);
 }
}

static void doErase(void) {
 do {
  char k[42];
  if(!isAlpha_(nextCh())) synErr();
  readName(k);
  if(accept('(')) expect(')');
  Arr *a = findArr(k);
  if(!a) err(5);
  freeArr(a);
 } while(accept(','));
}

static void doOption(void) {
 int n;
 if(!acceptWord("BASE")) synErr();
 n = parseLineNum();
 if(n > 1) synErr();
 if(arrList) err(10);
 optBase = n;
}

static void doDef(void) {
 if(acceptTok(kFN)) {
  char k[42];
  Fn *f;
  if(currLinePtr == 0) err(12);
  if(!isAlpha_(nextCh())) synErr();
  readName(k);
  for(f = fnList; f && strcmp(f->name, k); f = f->next);
  if(!f) {
   f = alloc(sizeof(Fn));
   strcpy(f->name, k);
   f->next = fnList;
   fnList = f;
  }
  f->lp = currLinePtr;
  f->pos = currPos;
  skipStmt();
 } else if(acceptTok(kUSR)) {
  if(isDig(cur())) currPos++;
  expect('=');
  evalN();
 } else {
  if(!acceptWord("SEG")) synErr();
  defSeg = 0;
  if(accept('=')) defSeg = toWord(evalN());
 }
}

static void doDefType(int t) {
 static const char types[4] = { '$', '%', '!', '#' };
 do {
  int d = nextCh(), e, c;
  if(!isAlpha_(d)) synErr();
  currPos++;
  e = d;
  if(accept('-')) {
   e = nextCh();
   if(!isAlpha_(e)) synErr();
   currPos++;
  }
  for(c = d; c <= e; c++) defT[c - 'A'] = types[t - kDEFSTR];
 } while(accept(','));
}

static void doSwap(void) {
 Ref a = getVarRef();
 expect(',');
 Ref b = getVarRef();
 unsigned char t[sizeof(double)];
 if(a.t != b.t) err(13);
 int n = eSize(a.t);
 memcpy(t, a.p, n);
 memmove(a.p, b.p, n);
 memcpy(b.p, t, n);
}

/* ----- Boucles, sous-programmes et conditions -------------------------------- */

/* Recherche du NEXT (ou WEND) correspondant, en sautant les blocs imbriqués */
static int scanTo(int open, int close) {
 int depth = 0;
 for(;;) {
  if(currPos >= currLen) {
   if(currLinePtr == 0 || currLinePtr >= nLines) return 0;
   loadLine(currLinePtr + 1);
   currPos = 0;
   continue;
  }
  int c = (unsigned char)currLine[currPos], t;
  if(c == '"') { skipString(); continue; }
  if(c == '\'') { currPos = currLen; continue; }
  t = tokAt(currPos);
  if(t > 0) skipTok();
  else currPos++;
  if(t == kREM) currPos = currLen;
  else if(t == kDATA) skipData();
  else if(t == open) depth++;
  else if(t == close) {
   if(close == kNEXT) {
    do {
     if(isAlpha_(nextCh())) {
      while(isName(cur())) currPos++;
      if(cur() && strchr("%!#$", cur())) currPos++;
     }
     if(depth == 0) return 1;
     depth--;
    } while(accept(','));
   } else {
    if(depth == 0) return 1;
    depth--;
   }
  }
 }
}

static void doNext(void) {
 do {
  int i = forSP;
  if(!i) err(1);
  if(!endOfStmt()) {
   void *id = getVarRef().p;
   while(i > 0 && forStk[i - 1].r.p != id) i--;
   if(!i) err(1);
  }
  forSP = i;
  ForRec f = forStk[i - 1];
  storeNum(f.r, loadNum(f.r) + f.stp);
  double v = loadNum(f.r);
  if((f.stp >= 0 && v <= f.lim) || (f.stp < 0 && v >= f.lim)) {
   loadLine(f.lp);
   currPos = f.pos;
   return;
  }
  forSP--;
 } while(accept(','));
}

static void doFor(void) {
 Ref r = getVarRef();
 double x, lim, stp = 1, v;
 int i;
 if(r.t == '$') err(13);
 expect('=');
 x = evalN();
 expectTok(kTO);
 lim = evalN();
 if(acceptTok(kSTEP)) stp = evalN();
 if(!endOfStmt()) synErr();
 if(r.t == '%') {
  lim = cint(lim);
  stp = cint(stp);
 } else if(r.t == '!') {
  lim = (float)lim;
  stp = (float)stp;
 }
 storeNum(r, x);
 for(i = forSP - 1; i >= 0; i--)
  if(forStk[i].r.p == r.p) {
   forSP = i;
   break;
  }
 if(forSP >= MAX_FOR) err(7);
 forStk[forSP].r = r;
 forStk[forSP].lim = lim;
 forStk[forSP].stp = stp;
 forStk[forSP].lp = currLinePtr;
 forStk[forSP].pos = currPos;
 forSP++;
 v = loadNum(r);
 if((stp >= 0 && v > lim) || (stp < 0 && v < lim)) {
  forSP--;
  if(!scanTo(kFOR, kNEXT)) err(26);
  if(accept(',')) doNext();
 }
}

static void doWhile(void) {
 int p = stmtPos, top;
 double v = evalN();
 top = whileSP > 0 && whileStk[whileSP - 1].lp == currLinePtr && whileStk[whileSP - 1].pos == p;
 if(v != 0) {
  if(!top) {
   if(whileSP >= MAX_WHILE) err(7);
   whileStk[whileSP].lp = currLinePtr;
   whileStk[whileSP++].pos = p;
  }
 } else {
  if(top) whileSP--;
  if(!scanTo(kWHILE, kWEND)) err(29);
 }
}

static void doWend(void) {
 if(!whileSP) err(30);
 loadLine(whileStk[whileSP - 1].lp);
 currPos = whileStk[whileSP - 1].pos;
 jumped = 1;
}

static GosubRec gosubFrame(int jmp, int ev) {
 GosubRec g = { currLinePtr, currPos, forSP, whileSP, jmp, ev };
 return g;
}

static void pushGosub(int n) {
 if(gosubSP >= MAX_GOSUB) err(7);
 GosubRec g = gosubFrame(0, 0);
 jumpTo(n);
 gosubStk[gosubSP++] = g;
}

static void doReturn(void) {
 if(!gosubSP) err(3);
 GosubRec g = gosubStk[--gosubSP];
 if(g.fsp < forSP) forSP = g.fsp;
 if(g.wsp < whileSP) whileSP = g.wsp;
 if(g.ev > 0 && evSt[g.ev] == 2) evSt[g.ev] = 1;
 if(isDigitNext()) jumpTo(parseLineNum());
 else {
  loadLine(g.lp);
  currPos = g.pos;
  jumped = g.jmp;
 }
}

/* Interception des événements : KEY(n), TIMER, COM(n), PEN, PLAY, STRIG(n) */
static int evParse(int t, int isOn) {
 double x = 0;
 long n;
 if(t != kPEN && (isOn || (t != kTIMER && t != kPLAY))) {
  expect('(');
  x = evalN();
  expect(')');
 }
 n = roundI(x);
 switch(t) {
  case kKEY: if(n < 1 || n > 20) err(5); return (int)n;
  case kTIMER:
   if(isOn) {
    if(x <= 0 || x > 86400) err(5);
    timerInt = x;
   }
   return 21;
  case kCOM: if(n < 1 || n > 2) err(5); return 21 + (int)n;
  case kPEN: return 24;
  case kPLAY: return 25;
  default:
   if(n < 0 || n > 6 || (n & 1)) err(5);
   return 26 + (int)n / 2;
 }
}

static void doEvSet(int i) {
 if(acceptTok(kON)) {
  evSt[i] = 1;
  if(i == 21) timerRef = secs();
 } else if(acceptTok(kOFF)) {
  evSt[i] = 0;
  evPend[i] = 0;
 } else if(acceptTok(kSTOP)) evSt[i] = 2;
 else synErr();
}

/* Déclenche un événement en attente : GOSUB implicite */
static void fireEvent(void) {
 int i, j;
 if(evSt[21] == 1) {
  double s = secs() - timerRef;
  if(s < 0) s += 86400;
  if(s >= timerInt) {
   evPend[21] = 1;
   timerRef = secs();
  }
 }
 for(i = 1; i < 30; i++) {
  if(!evPend[i] || evSt[i] != 1 || !evLine[i]) continue;
  evPend[i] = 0;
  if(gosubSP < MAX_GOSUB && findLine(evLine[i], &j)) {
   gosubStk[gosubSP++] = gosubFrame(1, i);
   evSt[i] = 2;
   gotoIdx(j);
  }
  return;
 }
}

static void doOn(void) {
 int t = peekTok(), n, l, k = 0, target = 0, isSub = 0;
 if(t == kKEY || t == kTIMER || t == kCOM || t == kPEN || t == kPLAY || t == kSTRIG) {
  skipTok();
  n = evParse(t, 1);
  expectTok(kGOSUB);
  l = parseLineNum();
  if(l != 0 && !findLine(l, NULL)) err(8);
  evLine[n] = l;
  return;
 }
 if(acceptTok(kERROR)) {
  expectTok(kGOTO);
  l = parseLineNum();
  if(l == 0) {
   onErrLine = 0;
   if(inHandler) {
    forceLine = errLin;
    err(errNum);
   }
  } else {
   if(!findLine(l, NULL)) err(8);
   onErrLine = l;
  }
  return;
 }
 n = evalI();
 if(n < 0 || n > 255) err(5);
 if(acceptTok(kGOSUB)) isSub = 1;
 else if(!acceptTok(kGOTO)) synErr();
 do {
  k++;
  l = parseLineNum();
  if(k == n) target = l;
 } while(accept(','));
 if(n == 0 || n > k) return;
 if(isSub) pushGosub(target);
 else jumpTo(target);
}

static void doIf(void) {
 int cond, isGoto;
 evaluate();
 needNum();
 cond = vn != 0;
 accept(',');
 isGoto = acceptTok(kGOTO);
 if(!isGoto && !acceptTok(kTHEN)) synErr();
 if(!cond) {
  /* Recherche du ELSE correspondant en tenant compte des IF imbriqués */
  int depth = 0;
  isGoto = 0;
  for(;;) {
   if(currPos >= currLen) return;
   int c = (unsigned char)currLine[currPos];
   if(c == '"') skipString();
   else if(c == '\'') currPos = currLen;
   else {
    int t = tokAt(currPos);
    if(t > 0) skipTok();
    else currPos++;
    if(t == kREM) currPos = currLen;
    else if(t == kDATA) skipData();
    else if(t == kIF) depth++;
    else if(t == kELSE) {
     if(!depth) break;
     depth--;
    }
   }
  }
 }
 if(isDigitNext()) jumpTo(parseLineNum());
 else if(isGoto) synErr();
 else jumped = 1;
}

/* ----- Programme : effacement, chargement, sauvegarde ------------------------ */

static void resetRun(void) {
 forSP = gosubSP = whileSP = 0;
 resetData();
}

static void clearVars(void) {
 nFields = 0;
 forSP = 0;
 while(arrList) freeArr(arrList);
 while(varList) freeVar(varList);
 freeFns();
 nVPtrs = 0;
}

static void clearAll(void) {
 clearVars();
 memset(defT, '!', sizeof defT);
 optBase = 0;
 resetRun();
 rndX = 0x4FC752;
 onErrLine = 0;
 inHandler = 0;
 contOk = 0;
 closeAll();
 memset(evSt, 0, sizeof evSt);
 memset(evPend, 0, sizeof evPend);
 memset(evLine, 0, sizeof evLine);
 strcpy(commonStr, ",");
}

static void addExt(char *s, size_t size) {
 const char *dot = strrchr(s, '.');
 if((!dot || strpbrk(dot, "/\\:")) && strlen(s) + 5 < size) strcat(s, ".BAS");
}

/* Lecture d'un programme enregistré en format binaire (en jetons) */
typedef struct { const unsigned char *d; long len, pos; int pend, eof; } Bin;

static int rb(Bin *b) {
 if(b->pend >= 0) {
  int c = b->pend;
  b->pend = -1;
  return c;
 }
 if(b->pos >= b->len) {
  b->eof = 1;
  return 0;
 }
 return b->d[b->pos++];
}

static int rw(Bin *b) {
 int low = rb(b);
 return low + rb(b) * 256;
}

static void binNum(Bin *b, char t, int k, Buf *s) {
 unsigned char m[8];
 char txt[48], *q = txt;
 double x;
 int i;
 for(i = 0; i < k; i++) m[i] = (unsigned char)rb(b);
 x = mbfToNum(m, k - 1);
 numToStr(x, t, txt);
 while(*q == ' ') q++;
 putStr(s, q);
 if(t == '#' && !strchr(q, 'D') && strlen(q) <= 8) put(s, '#');
 else if(t == '!' && !strchr(q, '.') && !strchr(q, 'E') && fabs(x) <= 32767) put(s, '!');
}

static int loadBinary(const unsigned char *data, long len) {
 static const char signs[] = ">=<+-*/^";
 Bin b = { data, len, 1, -1, 0 }; /* Saute la signature FF */
 do {
  if(rw(&b) == 0) break;
  int n = rw(&b), lit = 0, inQ = 0, dataM = 0, code;
  char line[256], num[24];
  Buf s = { line, 0, 255 };
  for(;;) {
   int c = rb(&b), c2, c3;
   if(c == 0 || b.eof) break;
   if(lit || (inQ && c != '"')) put(&s, c);
   else if(c == '"') { inQ = !inQ; put(&s, c); }
   else if(dataM) { put(&s, c); if(c == ':') dataM = 0; }
   else if(c == 0x0B) { sprintf(num, "&O%o", rw(&b)); putStr(&s, num); }
   else if(c == 0x0C) { sprintf(num, "&H%X", rw(&b)); putStr(&s, num); }
   else if(c == 0x0D || c == 0x0E) { sprintf(num, "%d", rw(&b)); putStr(&s, num); }
   else if(c == 0x0F) { sprintf(num, "%d", rb(&b)); putStr(&s, num); }
   else if(c >= 0x11 && c <= 0x1B) { sprintf(num, "%d", c - 0x11); putStr(&s, num); }
   else if(c == 0x1C) {
    int v = rw(&b);
    sprintf(num, "%d", v > 32767 ? v - 65536 : v);
    putStr(&s, num);
   } else if(c == 0x1D) binNum(&b, '!', 4, &s);
   else if(c == 0x1F) binNum(&b, '#', 8, &s);
   else if(c == ':') {
    c2 = rb(&b);
    if(c2 == 0xA1) putTok(&s, kELSE);
    else if(c2 == 0x8F) {
     /* « :REM' » est la forme en jetons de l'apostrophe ; un « :REM »
        ordinaire doit conserver son deux-points */
     c3 = rb(&b);
     if(c3 == 0xD9) put(&s, '\'');
     else {
      put(&s, ':');
      putTok(&s, kREM);
      b.pend = c3;
     }
     lit = 1;
    } else {
     put(&s, ':');
     b.pend = c2;
    }
   } else if(c == 0x8F) {
    c2 = rb(&b);
    if(c2 == 0xD9) put(&s, '\'');
    else {
     putTok(&s, kREM);
     b.pend = c2;
    }
    lit = 1;
   } else if(c == 0x84) { putTok(&s, kDATA); dataM = 1; }
   else if(c >= 0xE6 && c <= 0xED) put(&s, signs[c - 0xE6]);
   else if(c == 0xF4) put(&s, '\\');
   else if(c == 0xD9) put(&s, '\'');
   else if(c >= 0xFD) {
    c2 = rb(&b) - 0x81 + (c == 0xFD ? 205 : c == 0xFE ? 165 : 128);
    if(c2 >= 128 && c2 <= 215) putTok(&s, c2);
   } else put(&s, c);
  }
  line[s.n] = 0;
  code = storeLine(n, line);
  if(code) return code;
 } while(!b.eof);
 return 0;
}

/* Charge (ou fusionne) les lignes d'un fichier ; retourne un numéro d'erreur */
static int loadData(const unsigned char *data, long len, int merge) {
 long i = 0;
 if(len && data[0] == 0xFF) return merge ? 54 : loadBinary(data, len);
 if(len && data[0] == 0xFE) return 54; /* Fichier protégé */
 if(len >= 3 && !memcmp(data, "\xEF\xBB\xBF", 3)) i = 3;
 while(i < len && data[i] != EOFC) {
  char s[256], tok[256];
  int n = 0, p = 0, code;
  long num = 0;
  while(i < len && data[i] != '\r' && data[i] != '\n' && data[i] != EOFC) {
   if(n < 255 && data[i]) s[n++] = (char)data[i];
   i++;
  }
  s[n] = 0;
  if(i < len && data[i] == '\r') i++;
  if(i < len && data[i] == '\n') i++;
  ltrimz(s);
  if(!s[0]) continue;
  if(!isDig(s[0])) return 66;
  while(isDig(s[p])) {
   if(num < 100000) num = num * 10 + s[p] - '0';
   p++;
  }
  if(num > 65529) return 2;
  ltrimz(s + p);
  crunch(s + p, tok);
  code = storeLine((int)num, tok);
  if(code) return code;
 }
 return 0;
}

static void loadProgram(const Str *name, int merge) {
 char path[1024], shown[256];
 unsigned char *data = NULL;
 long len = 0, cap = 0;
 FILE *f;
 int code;
 dosPath(name, path);
 if(!path[0]) err(64);
 addExt(path, sizeof path);
 copyz(shown, path, sizeof shown);
 findFile(path, sizeof path);
 errno = 0;
 f = isDir(path) ? NULL : fopen(path, "rb");
 if(!f) err(ioError(path));
 for(;;) {
  if(len == cap) {
   unsigned char *d = cap < 4L * 1024 * 1024 ? realloc(data, cap += 16384) : NULL;
   if(!d) {
    free(data);
    fclose(f);
    err(7);
   }
   data = d;
  }
  size_t got = fread(data + len, 1, cap - len, f);
  if(!got) break;
  len += (long)got;
 }
 fclose(f);
 if(!merge) freeLines();
 code = loadData(data, len, merge);
 free(data);
 if(code) err(code);
 copyz(fileName, shown, sizeof fileName);
}

static void doSave(void) {
 Str name;
 char path[1024], text[2048], w[16];
 FILE *f;
 int i;
 strC(&name, fileName);
 if(hasArg()) evalS(&name);
 if(accept(',')) readWord(w, sizeof w);
 dosPath(&name, path);
 if(!path[0]) err(64);
 addExt(path, sizeof path);
 errno = 0;
 f = isDir(path) ? NULL : fopen(path, "wb");
 if(!f) err(ioError(path));
 for(i = 0; i < nLines; i++) {
  detok(prog[i].text, text, sizeof text);
  fprintf(f, "%d %s" EOL, prog[i].num, text);
 }
 if(fclose(f)) err(61);
 copyz(fileName, path, sizeof fileName);
}

static void parseRange(int *a, int *b) {
 *a = 0;
 *b = 65535;
 if(isDigitNext()) {
  *a = *b = parseLineNum();
  if(accept('-')) {
   *b = 65535;
   if(isDigitNext()) *b = parseLineNum();
  }
 } else if(accept('-')) *b = parseLineNum();
}

static void doList(int dev) {
 int a, b, i;
 char text[2048], num[16];
 parseRange(&a, &b);
 outF = dev;
 for(i = 0; i < nLines && !breakFlag; i++) {
  if(prog[i].num < a || prog[i].num > b) continue;
  sprintf(num, "%d ", prog[i].num);
  outS(num);
  detok(prog[i].text, text, sizeof text);
  outS(text);
  outLn();
  pollKey();
 }
 breakFlag = 0;
 outF = 0;
 stopExec = 1;
}

static int deleteRange(int a, int b) {
 int i, n = 0;
 for(i = nLines; i >= 1; i--)
  if(prog[i - 1].num >= a && prog[i - 1].num <= b) {
   removeLine(i);
   n++;
  }
 return n;
}

static void doDelete(void) {
 int a, b;
 parseRange(&a, &b);
 if(!deleteRange(a, b)) err(5);
 clearAll();
 stopExec = 1;
}

/* Renumérote les références d'une ligne ; out : 2048 octets */
static void renumLine(const Line *line, int i0, int newNum, int step, char *out) {
 const char *s = line->text;
 int len = (int)strlen(s), p = 0, copied = 0, t;
 Buf o = { out, 0, 2047 };
#define FLUSH(to) while(copied < (to)) put(&o, s[copied++])
 while(p < len) {
  int c = (unsigned char)s[p];
  if(c == '"') {
   do p++; while(p < len && s[p] != '"');
   p++;
   continue;
  }
  if(c == '\'' || c == 0x80 + kREM || c == 0x80 + kDATA) break;
  if(c == 0xFF) {
   t = p + 1 < len ? (unsigned char)s[p + 1] : 0;
   p += 2;
  } else {
   t = c - 0x80;
   p++;
  }
  if(t != kGOTO && t != kGOSUB && t != kTHEN && t != kELSE && t != kRESTORE &&
     t != kRESUME && t != kRUN) continue;
  for(;;) {
   long n = 0;
   int q, j;
   while(p < len && s[p] == ' ') p++;
   if(p >= len || !isDig(s[p])) break;
   q = p;
   while(p < len && isDig(s[p])) {
    if(n < 100000) n = n * 10 + s[p] - '0';
    p++;
   }
   if(n <= 65529 && findLine((int)n, &j)) {
    if(j >= i0) {
     char u[16];
     FLUSH(q);
     sprintf(u, "%d", newNum + (j - i0) * step);
     putStr(&o, u);
     copied = p;
    }
   } else if(n != 0) {
    char msg[80];
    sprintf(msg, "Ligne %ld indéfinie" MSG_AT_LINE "%d", n, line->num);
    screenMsg(msg);
   }
   while(p < len && s[p] == ' ') p++;
   if(p >= len || s[p] != ',') break;
   p++;
  }
 }
 FLUSH(len);
#undef FLUSH
 out[o.n] = 0;
}

static void doRenum(void) {
 int newNum = 10, old = 0, step = 10, i0, i;
 if(isDigitNext()) newNum = parseLineNum();
 if(accept(',')) {
  if(isDigitNext()) old = parseLineNum();
  if(accept(',')) step = parseLineNum();
 }
 findLine(old, &i0);
 if(step == 0 || (i0 > 1 && i0 <= nLines && prog[i0 - 2].num >= newNum) ||
    newNum + (double)(nLines - i0) * step > 65529) err(5);
 char **texts = alloc(nLines * sizeof(char *) + 1);
 for(i = 0; i < nLines; i++) {
  char out[2048];
  renumLine(&prog[i], i0, newNum, step, out);
  if(strlen(out) > 255) out[255] = 0;
  texts[i] = malloc(strlen(out) + 1);
  if(texts[i]) strcpy(texts[i], out);
 }
 for(i = 0; i < nLines; i++)
  if(texts[i]) {
   free(prog[i].text);
   prog[i].text = texts[i];
  }
 free(texts);
 for(i = i0; i <= nLines; i++) prog[i - 1].num = newNum + (i - i0) * step;
 clearAll();
 stopExec = 1;
}

/* ----- Commandes du système de fichiers -------------------------------------- */

/* Comparaison DOS avec les jokers * et ?, sans tenir compte de la casse */
static int wild(const char *m, const char *s) {
 if(!*m) return !*s;
 if(*m == '*') return wild(m + 1, s) || (*s && wild(m, s + 1));
 if(!*s) return 0;
 if(*m != '?' && up((unsigned char)*m) != up((unsigned char)*s)) return 0;
 return wild(m + 1, s + 1);
}

static int cmpName(const void *a, const void *b) {
 return strcmp(*(char *const *)a, *(char *const *)b);
}

/* Fichiers correspondant à un nom DOS avec jokers : noms triés, sans chemin.
   dir reçoit le préfixe du chemin. */
static char **matchFiles(const Str *pattern, char *dir, int *count) {
 char path[1024], *p, *mask, **list = NULL;
 int n = 0, cap = 0;
 dosPath(pattern, path);
 if(isDir(path)) {
  size_t l = strlen(path);
  if(l && path[l - 1] != '/') strcat(path, "/");
  strcat(path, "*");
 }
 p = strrchr(path, '/');
 mask = p ? p + 1 : path;
 if(p) sprintf(dir, "%.*s", (int)(mask - path), path);
 else dir[0] = 0;
 if(!strcmp(mask, "*.*")) mask = "*";
 DIR *d = opendir(dir[0] ? dir : ".");
 *count = 0;
 if(!d) return NULL;
 struct dirent *e;
 while((e = readdir(d)) != NULL) {
  if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !wild(mask, e->d_name)) continue;
  if(n == cap) {
   char **l = realloc(list, (cap += 64) * sizeof(char *));
   if(!l) break;
   list = l;
  }
  list[n] = malloc(strlen(e->d_name) + 1);
  if(list[n]) strcpy(list[n++], e->d_name);
 }
 closedir(d);
 if(n) qsort(list, n, sizeof(char *), cmpName);
 *count = n;
 return list;
}

static void freeList(char **l, int n) {
 while(n) free(l[--n]);
 free(l);
}

static double diskFree(void) {
#ifdef _WIN32
 ULARGE_INTEGER a;
 if(GetDiskFreeSpaceExA(NULL, &a, NULL, NULL)) return (double)a.QuadPart;
#else
 struct statvfs s;
 if(statvfs(".", &s) == 0) return (double)s.f_bavail * s.f_frsize;
#endif
 return 0;
}

static void doFiles(void) {
 Str pattern;
 char dir[1024], buf[1100], **list;
 int count, i;
 strC(&pattern, "*.*");
 if(!endOfStmt()) evalS(&pattern);
 list = matchFiles(&pattern, dir, &count);
 if(!count) {
  free(list);
  err(53);
 }
 outF = 0;
 outS(getcwd(buf, sizeof buf) ? buf : ".");
 outLn();
 for(i = 0; i < count; i++) {
  const char *name = list[i], *dot = strchr(name, '.');
  int len = (int)strlen(name), l;
  if(dot && dot > name && dot - name <= 8 && len - (dot - name) - 1 <= 3)
   snprintf(buf, 300, "%-8.*s%s", (int)(dot - name), name, dot);
  else if(!dot && len <= 8) snprintf(buf, 300, "%-8s", name);
  else snprintf(buf, 300, "%s", name);
  for(l = (int)strlen(buf); l < 12; l++) strcat(buf, " ");
  char full[1100];
  snprintf(full, sizeof full, "%s%s", dir, name);
  if(isDir(full)) strcat(buf, "<DIR>");
  for(l = (int)strlen(buf); l < 18; l++) strcat(buf, " ");
  strcat(buf, " ");
  if(outCol() + (int)strlen(buf) > scrW) outLn();
  outS(buf);
 }
 freeList(list, count);
 if(outCol() > 0) outLn();
 sprintf(buf, "%.0f octets libres", diskFree());
 outS(buf);
 outLn();
}

static void doKill(void) {
 Str pattern;
 char dir[1024], **list, full[2048];
 int count, i, found = 0, failed = 0;
 evalS(&pattern);
 list = matchFiles(&pattern, dir, &count);
 for(i = 0; i < count; i++) {
  snprintf(full, sizeof full, "%s%s", dir, list[i]);
  if(isDir(full)) continue;
  found = 1;
  if(remove(full)) failed = 1;
 }
 freeList(list, count);
 if(!found) err(53);
 if(failed) err(70);
}

static void doName(void) {
 Str a, b;
 char old[1024], neu[1024];
 evalS(&a);
 if(!acceptWord("AS")) synErr();
 evalS(&b);
 dosPath(&a, old);
 dosPath(&b, neu);
 findFile(old, sizeof old);
 if(!exists(old)) err(53);
 if(exists(neu)) err(58);
 errno = 0;
 if(rename(old, neu)) err(errno == EXDEV ? 74 : ioError(neu));
}

static void doDir(int t) {
 Str d;
 char path[1024];
 int r;
 evalS(&d);
 dosPath(&d, path);
 r = t == kCHDIR ? chdir(path) : t == kMKDIR ? make_dir(path) : rmdir(path);
 if(r) err(t == kCHDIR ? 76 : 75);
}

static void doShell(void) {
 Str c;
 strC(&c, "");
 if(!endOfStmt()) evalS(&c);
 if(!c.n) {
#ifdef _WIN32
  const char *s = getenv("COMSPEC");
  strC(&c, s ? s : "cmd.exe");
#else
  strC(&c, "/bin/sh");
#endif
 }
 ansi("r");
 fflush(stdout);
 rawMode(0);
 if(system((const char *)c.s) == -1) err(5);
 rawMode(1);
 if(!inGraph) {
  ansi("%d;%dr", vTop, vBot);
  ansi("%d;1H", vBot);
  scrRow = vBot;
  scrCol = 0;
  showFunctionKey();
 }
}

/* L'horloge du système n'est pas modifiée : la valeur est seulement vérifiée */
static void doSetDateTime(int t) {
 Str s;
 long n[3] = { 0, 0, 0 };
 const char *p;
 char *end;
 int i;
 expect('=');
 evalS(&s);
 p = (const char *)s.s;
 for(i = 0; i < 3; i++) {
  if(isDig(*p)) {
   n[i] = strtol(p, &end, 10);
   p = end;
  }
  if(*p && strchr("-/:", *p)) p++;
 }
 if(t == kDATE) {
  if(n[0] < 1 || n[0] > 12 || n[1] < 1 || n[1] > 31) err(5);
 } else if(n[0] > 23 || n[1] > 59 || n[2] > 59) err(5);
}

static void doRandomize(void) {
 double x = 0;
 if(endOfStmt()) {
  int ok;
  do {
   char s[256] = "";
   int p = 0, code;
   char t;
   outF = 0;
   outS("Germe du générateur aléatoire (-32768 à 32767)? ");
   if(!editLine(s)) {
    outLn();
    doBreak(stmtPos);
    return;
   }
   ok = scanNum(s, &p, 1, &x, &t, &code) && !code;
   while(s[p] == ' ' || s[p] == '\t') p++;
   if(s[p]) ok = 0;
  } while(!ok || x < -32768 || x > 32767);
 } else x = evalN();
 rndX = (rndX & 0xFF) | ((uint32_t)(roundI(x) & 0xFFFF) << 8);
 doRnd(1);
}

/* ----- Écran et clavier ------------------------------------------------------ */

static void bar(int x1, int y1, int x2, int y2, int c) {
 int x, y;
 if(x1 < -gw) x1 = -gw;
 if(y1 < -gh) y1 = -gh;
 if(x2 > 2 * gw) x2 = 2 * gw;
 if(y2 > 2 * gh) y2 = 2 * gh;
 for(y = y1; y <= y2; y++)
  for(x = x1; x <= x2; x++) putPixel(x, y, c);
}

static void line(int x1, int y1, int x2, int y2, int c) {
 int dx = abs(x2 - x1), dy = -abs(y2 - y1), ix = x1 < x2 ? 1 : -1, iy = y1 < y2 ? 1 : -1;
 int e = dx + dy, guard;
 for(guard = 0; guard < 200000; guard++) {
  putPixel(x1, y1, c);
  if(x1 == x2 && y1 == y2) break;
  int e2 = 2 * e;
  if(e2 >= dy) { e += dy; x1 += ix; }
  if(e2 <= dx) { e += dx; y1 += iy; }
 }
}

static void rectangle(int x1, int y1, int x2, int y2, int c) {
 line(x1, y1, x2, y1, c);
 line(x2, y1, x2, y2, c);
 line(x2, y2, x1, y2, c);
 line(x1, y2, x1, y1, c);
}

static void ellipse(int x, int y, int a1, int a2, int rx, int ry, int c) {
 int steps, i, px = 0, py = 0;
 if(a2 < a1) a2 += 360;
 steps = (int)((double)(rx + ry) * (a2 - a1) / 45);
 if(steps < 8) steps = 8;
 if(steps > 4000) steps = 4000;
 for(i = 0; i <= steps; i++) {
  double t = (a1 + (double)(a2 - a1) * i / steps) * PI / 180;
  int nx = (int)roundI(x + rx * cos(t)), ny = (int)roundI(y - ry * sin(t));
  if(!i) putPixel(nx, ny, c);
  else line(px, py, nx, ny, c);
  px = nx;
  py = ny;
 }
}

static void doCls(void) {
 if(!endOfStmt()) evalI();
 if(inGraph) {
  if(viewOn) bar(0, 0, vx2 - vx1, vy2 - vy1, 0);
  else memset(pix, 0, sizeof pix);
  memset(gText, 0, sizeof gText);
  gCol = gRow = 0;
  gDirty = 1;
  ansi("2J");
  return;
 }
 clearScreen();
 if(keyFunction) showFunctionKey();
}

/* Séquence ANSI d'une couleur DOS */
static int ansiColor(int c, int base) {
 static const int map[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
 return base + map[c & 7] + ((c & 8) ? 60 : 0);
}

static void doColor(void) {
 int f = -1, b = -1;
 if(hasArg()) f = evalI();
 if(accept(',')) {
  if(hasArg()) b = evalI();
  if(accept(',')) evalI();
 }
 if(f > 31 || b > 15) err(5);
 if(inGraph) {
  if(gMode == 1) {
   if(f >= 0) gBack = f & 15;
  } else {
   if(f >= 0) gFore = gColor(f);
   if(b >= 0) gBack = b;
  }
  gDirty = 1;
  return;
 }
 if(f >= 0) ansi("%s;%dm", f > 15 ? "5" : "25", ansiColor(f & 15, 30));
 if(b >= 0) ansi("%dm", ansiColor(b & 7, 40));
}

static void doLocate(void) {
 int graph = graphText();
 int r = graph ? gRow + 1 : scrRow, c = (graph ? gCol : scrCol) + 1;
 if(hasArg()) r = evalI();
 if(accept(',')) {
  if(hasArg()) c = evalI();
  while(accept(',')) if(hasArg()) evalI();
 }
 if(graph) {
  if(r < 1 || r > 24 || c < 1 || c > scrW) err(5);
  gRow = r - 1;
  gCol = c - 1;
  return;
 }
 /* La ligne 25 est accessible lorsque les touches de fonction sont masquées */
 if(r < vTop || r > (vBot == 24 && !keyFunction ? 25 : vBot) || c < 1 || c > scrW) err(5);
 if(ttyOut) printf("\033[%d;%dH", r, c);
 else {
  /* Sortie redirigée : on approche la position avec des espaces */
  if(r != scrRow || c - 1 < scrCol) {
   putchar('\n');
   scrCol = 0;
  }
  printf("%*s", c - 1 - scrCol, "");
 }
 scrRow = r;
 scrCol = c - 1;
}

static void doKey(void) {
 int n, i;
 if(nextCh() == '(') doEvSet(evParse(kKEY, 0));
 else if(acceptTok(kON)) {
  keyFunction = 1;
  showFunctionKey();
 } else if(acceptTok(kOFF)) {
  keyFunction = 0;
  showFunctionKey();
 } else if(acceptTok(kLIST)) {
  for(n = 1; n <= 10; n++) {
   char b[40];
   int l = sprintf(b, "F%d ", n);
   for(i = 0; keyList[n][i]; i++) if(keyList[n][i] != '\r') b[l++] = keyList[n][i];
   outB(b, l);
   outLn();
  }
 } else {
  Str s;
  n = evalI();
  expect(',');
  evalS(&s);
  if(n < 1 || n > 10) err(5);
  copyz(keyList[n], (char *)s.s, sizeof keyList[n]);
  if(keyFunction) showFunctionKey();
 }
}

static void doWidth(void) {
 int n;
 if(nextCh() == '"' || nextCh() == '#') {
  skipStmt();
  return;
 }
 n = evalI();
 if(accept(',')) evalI();
 if(n != 40 && n != 80) err(5);
 scrW = n;
 vTop = 1;
 vBot = 24;
 clearScreen();
}

/* ----- Son (sans carte son : seules les durées sont respectées) -------------- */

static void delay(double ms) {
 if(!ttyOut) return;
 fflush(stdout);
 sleepMs(ms);
}

static void doSound(void) {
 double f = evalN(), d;
 expect(',');
 d = evalN();
 if((f < 37 && f != 0) || f > 32767 || d < 0 || d > 65535) err(5);
 delay(d * 1000 / 18.2);
}

/* Nombre d'une chaîne PLAY, ou def s'il est absent */
static int playNum(const Str *s, int *i, int def) {
 int v = 0;
 while(*i < s->n && s->s[*i] == ' ') (*i)++;
 if(*i < s->n && s->s[*i] == '=') {
  (*i)++;
  return subNum(s, i);
 }
 if(*i >= s->n || !isDig(s->s[*i])) return def;
 while(*i < s->n && isDig(s->s[*i])) {
  if(v < 1000) v = v * 10 + s->s[*i] - '0';
  (*i)++;
 }
 return v;
}

static void playStr(const Str *s, int depth) {
 int i = 0;
 if(depth > 8) err(7);
 while(i < s->n && !breakFlag) {
  int c = up(s->s[i++]), note = 0, l = 0;
  if(c >= 'A' && c <= 'G') {
   note = 1;
   if(i < s->n && s->s[i] && strchr("#+-", s->s[i])) i++;
   l = playNum(s, &i, pLen);
  } else switch(c) {
   case 'N': playNum(s, &i, 0); note = 1; l = pLen; break;
   case 'P': case 'R': note = 1; l = playNum(s, &i, pLen); break;
   case 'O': pOct = playNum(s, &i, 4) % 7; break;
   case '>':
    if(pOct < 6) pOct++;
    break;
   case '<':
    if(pOct > 0) pOct--;
    break;
   case 'L': pLen = playNum(s, &i, 4); break;
   case 'T': pTempo = playNum(s, &i, 120); break;
   case 'X': {
    Ref r;
    if(subRef(s, &i, &r) && r.t == '$') {
     Str x;
     getStrP(r.p, &x);
     playStr(&x, depth + 1);
    }
    break;
   }
   case 'M': if(i < s->n) i++; break;
  }
  if(pLen < 1 || pLen > 64 || pTempo < 32 || pTempo > 255) {
   pLen = 4;
   pTempo = 120;
   err(5);
  }
  if(note) {
   double d;
   if(l < 1 || l > 64) l = pLen;
   d = 240000.0 / (pTempo * l);
   while(i < s->n && s->s[i] == '.') {
    d *= 1.5;
    i++;
   }
   delay(d);
  }
 }
}

/* ----- Graphiques ------------------------------------------------------------- */

static void needGraph(void) { if(!inGraph) err(5); }

static void pair(double *a, double *b) {
 expect('(');
 *a = evalN();
 expect(',');
 *b = evalN();
 expect(')');
}

/* Coordonnées [STEP](x,y), converties en points */
static void parseXY(int *x, int *y) {
 int rel = acceptTok(kSTEP);
 double a, b;
 pair(&a, &b);
 if(rel) {
  a += unX(glx);
  b += unY(gly);
 }
 *x = mapX(a);
 *y = mapY(b);
}

static int optColor(void) {
 if(hasArg()) return gColor(evalI());
 return gFore;
}

static void doScreen(void) {
 int m = 0;
 if(nextCh() != ',') m = evalI();
 while(accept(',')) if(hasArg()) evalI();
 if(m == 0) {
  if(inGraph) {
   renderGraph();
   inGraph = 0;
   scrW = 80;
   vTop = 1;
   vBot = 24;
   clearScreen();
   if(keyFunction) showFunctionKey();
  }
  return;
 }
 if(m != 1 && m != 2 && m != 7 && m != 8 && m != 9) err(5);
 if(!inGraph) ansi("2J");
 inGraph = 1;
 viewOn = winOn = 0;
 vox = voy = 0;
 gMode = m;
 gw = m == 1 || m == 7 ? 320 : 640;
 gh = m == 9 ? 350 : 200;
 gFore = 15;
 if(m == 1) gFore = gColor(3);
 gBack = 0;
 scrW = gw / 8;
 glx = gw / 2;
 gly = gh / 2;
 gCol = gRow = 0;
 memset(pix, 0, sizeof pix);
 memset(gText, 0, sizeof gText);
 resetPalette();
 gDirty = 1;
}

static void doPset(int isSet) {
 int x, y, c;
 needGraph();
 parseXY(&x, &y);
 c = isSet ? gFore : 0;
 if(accept(',')) c = gColor(evalI());
 putPixel(sx(x), sy(y), c);
 glx = x;
 gly = y;
}

static void doLine(void) {
 int x1, y1, x2, y2, c, ax, ay, bx, by;
 char b[4] = "";
 needGraph();
 x1 = glx;
 y1 = gly;
 if(nextCh() != '-') parseXY(&x1, &y1);
 expect('-');
 glx = x1;
 gly = y1;
 parseXY(&x2, &y2);
 c = gFore;
 if(accept(',')) {
  c = optColor();
  if(accept(',')) readWord(b, sizeof b);
 }
 ax = sx(x1);
 ay = sy(y1);
 bx = sx(x2);
 by = sy(y2);
 if(!strcmp(b, "B")) rectangle(ax, ay, bx, by, c);
 else if(!strcmp(b, "BF"))
  bar(ax < bx ? ax : bx, ay < by ? ay : by, ax > bx ? ax : bx, ay > by ? ay : by, c);
 else line(ax, ay, bx, by, c);
 glx = x2;
 gly = y2;
}

static void doCircle(void) {
 int x, y, c;
 double r, a1 = 0, a2 = 2 * PI, asp, rx, ry;
 needGraph();
 parseXY(&x, &y);
 expect(',');
 r = evalN();
 c = gFore;
 asp = 4.0 / 3 * gh / gw;
 if(accept(',')) {
  c = optColor();
  if(accept(',')) {
   if(nextCh() != ',') a1 = fabs(evalN());
   if(accept(',')) {
    if(nextCh() != ',') a2 = fabs(evalN());
    if(accept(',')) asp = evalN();
   }
  }
 }
 if(winOn) r = r * (vWid() - 1) / fabs(wx2 - wx1);
 if(asp <= 0) asp = 1;
 rx = r;
 ry = r * asp;
 if(asp > 1) {
  rx = r / asp;
  ry = r;
 }
 rx = fmin(fabs(rx), 4000);
 ry = fmin(fabs(ry), 4000);
 ellipse(sx(x), sy(y), (int)(fmod(a1, 7) * 180 / PI + 0.5), (int)(fmod(a2, 7) * 180 / PI + 0.5),
         (int)rx, (int)ry, c);
 glx = x;
 gly = y;
}

static int paintable(int x, int y, int border, int c) {
 int p = getPixel(x, y);
 return p != border && p != c;
}

static void doPaint(void) {
 static int stack[2 * MAX_GW * MAX_GH / 2];
 const int max = (int)(sizeof stack / sizeof stack[0]);
 int x, y, c, b = -1, x1, y1, x2, y2, maxX, maxY, n = 0;
 needGraph();
 parseXY(&x, &y);
 c = gFore;
 if(accept(',')) {
  c = optColor();
  if(accept(',')) b = gColor(evalI());
 }
 if(b < 0) b = c;
 viewRect(&x1, &y1, &x2, &y2);
 maxX = x2 - x1;
 maxY = y2 - y1;
 x = sx(x);
 y = sy(y);
 if(x < 0 || y < 0 || x > maxX || y > maxY) return;
 stack[n++] = y * MAX_GW + x;
 while(n) {
  int q = stack[--n], xl, xr, dy, i;
  x = q % MAX_GW;
  y = q / MAX_GW;
  if(!paintable(x, y, b, c)) continue;
  xl = xr = x;
  while(xl > 0 && paintable(xl - 1, y, b, c)) xl--;
  while(xr < maxX && paintable(xr + 1, y, b, c)) xr++;
  line(xl, y, xr, y, c);
  for(dy = -1; dy <= 1; dy += 2) {
   int run = 0;
   if(y + dy < 0 || y + dy > maxY) continue;
   for(i = xl; i <= xr; i++) {
    int f = paintable(i, y + dy, b, c);
    if(f && !run && n < max) stack[n++] = (y + dy) * MAX_GW + i;
    run = f;
   }
  }
 }
}

/* Nombre signé d'une chaîne DRAW, ou def s'il est absent */
static int drawNum(const Str *s, int *i, int def) {
 int neg = 0, v = 0;
 while(*i < s->n && s->s[*i] == ' ') (*i)++;
 if(*i < s->n && (s->s[*i] == '+' || s->s[*i] == '-')) neg = s->s[(*i)++] == '-';
 if(*i < s->n && s->s[*i] == '=') {
  (*i)++;
  v = subNum(s, i);
 } else if(*i < s->n && isDig(s->s[*i])) {
  while(*i < s->n && isDig(s->s[*i])) {
   if(v < 10000) v = v * 10 + s->s[*i] - '0';
   (*i)++;
  }
 } else v = def;
 return neg ? -v : v;
}

static void drawStr(const Str *s, int depth) {
 static const char names[] = "UDLREFGH";
 static const int dirs[8][2] = { {0,-1}, {0,1}, {-1,0}, {1,0}, {1,-1}, {1,1}, {-1,1}, {-1,-1} };
 int i = 0, noDraw = 0, noMove = 0;
 if(depth > 8) err(7);
 while(i < s->n) {
  int c = up(s->s[i++]), x, y;
  const char *d = c ? strchr(names, c) : NULL;
  switch(c) {
   case 'B': noDraw = 1; break;
   case 'N': noMove = 1; break;
   case 'C': gFore = gColor(drawNum(s, &i, 15)); break;
   case 'S': drawScale = drawNum(s, &i, 4); break;
   case 'A': drawNum(s, &i, 0); break;
   case 'X': {
    Ref r;
    if(subRef(s, &i, &r) && r.t == '$') {
     Str sub;
     getStrP(r.p, &sub);
     drawStr(&sub, depth + 1);
    }
    break;
   }
  }
  if(!d && c != 'M') continue;
  if(c == 'M') {
   int rel;
   while(i < s->n && s->s[i] == ' ') i++;
   rel = i < s->n && (s->s[i] == '+' || s->s[i] == '-');
   x = drawNum(s, &i, rel ? 0 : glx);
   if(rel) x = glx + x * drawScale / 4;
   if(i < s->n && s->s[i] == ',') i++;
   y = drawNum(s, &i, rel ? 0 : gly);
   if(rel) y = gly + y * drawScale / 4;
  } else {
   int n = drawNum(s, &i, 1) * drawScale / 4;
   x = glx + dirs[d - names][0] * n;
   y = gly + dirs[d - names][1] * n;
  }
  x = clipC(x);
  y = clipC(y);
  if(!noDraw) line(sx(glx), sy(gly), sx(x), sy(y), gFore);
  if(!noMove) {
   glx = x;
   gly = y;
  }
  noDraw = noMove = 0;
 }
}

/* Référence à un tableau (nom seul ou élément de départ) */
static Arr *arrRef(long *o) {
 char k[42];
 int p;
 skipSp();
 p = currPos;
 if(!isAlpha_(cur())) synErr();
 readName(k);
 *o = 0;
 if(cur() == '(' || cur() == '[') {
  currPos = p;
  Ref r = getVarRef();
  Arr *a = findArr(k);
  *o = (long)((unsigned char *)r.p - a->data);
 }
 Arr *a = findArr(k);
 if(!a) err(5);
 return a;
}

static int getInt(const Arr *a, long o) {
 int v = a->data[o] | (a->data[o + 1] << 8);
 return v > 32767 ? v - 65536 : v;
}

/* GET et PUT graphiques, au format du GW-BASIC */
static void doGraphGetPut(int isPut) {
 int x1, y1, x2 = 0, y2 = 0, w, h, bits, act = kXOR, x, y, rowBytes, mask, t;
 long o;
 needGraph();
 parseXY(&x1, &y1);
 if(!isPut) {
  expect('-');
  parseXY(&x2, &y2);
 }
 expect(',');
 Arr *a = arrRef(&o);
 if(isPut && accept(',')) {
  act = peekTok();
  if(act == kPSET || act == kPRESET || act == kAND || act == kOR || act == kXOR) skipTok();
  else synErr();
 }
 if(a->name[strlen(a->name) - 1] == '$') err(13);
 bits = gMode == 1 ? 2 : gMode == 2 ? 1 : 4;
 if(isPut) {
  if(o + 4 > a->size) err(5);
  w = getInt(a, o) / bits;
  h = getInt(a, o + 2);
  x2 = x1 + w - 1;
  y2 = y1 + h - 1;
 } else {
  if(x1 > x2) { t = x1; x1 = x2; x2 = t; }
  if(y1 > y2) { t = y1; y1 = y2; y2 = t; }
  w = x2 - x1 + 1;
  h = y2 - y1 + 1;
 }
 rowBytes = (w * bits + 7) / 8;
 if(w < 1 || h < 1 || 4 + (long)rowBytes * h > a->size - o || x1 < 0 || y1 < 0 ||
    x2 >= gw || y2 >= gh) err(5);
 if(!isPut) {
  unsigned char *d = a->data + o;
  d[0] = (unsigned char)(w * bits);
  d[1] = (unsigned char)((w * bits) >> 8);
  d[2] = (unsigned char)h;
  d[3] = (unsigned char)(h >> 8);
  memset(d + 4, 0, (size_t)rowBytes * h);
 }
 mask = (1 << bits) - 1;
 for(y = 0; y < h; y++)
  for(x = 0; x < w; x++) {
   long q = o + 4 + (long)y * rowBytes + x * bits / 8;
   int e = 8 - bits - (x * bits) % 8;
   int c = logColor(getPixel(sx(x1 + x), sy(y1 + y)));
   if(isPut) {
    int v = (a->data[q] >> e) & mask;
    if(act == kPSET) c = v;
    else if(act == kPRESET) c = ~v & mask;
    else if(act == kAND) c &= v;
    else if(act == kOR) c |= v;
    else c ^= v;
    putPixel(sx(x1 + x), sy(y1 + y), gColor(c));
   } else a->data[q] |= (unsigned char)((c & mask) << e);
  }
}

static void setPal(int a, int c) {
 if(inGraph) {
  palette[gColor(a) & 15] = c;
  gDirty = 1;
 }
}

static void doPalette(void) {
 int a, c;
 if(endOfStmt()) {
  resetPalette();
  gDirty = 1;
  return;
 }
 if(acceptTok(kUSING)) {
  long o;
  int i;
  Arr *ar = arrRef(&o);
  if(ar->name[strlen(ar->name) - 1] != '%') err(13);
  if(o + 32 > ar->size) err(5);
  for(i = 0; i < 16; i++) {
   c = getInt(ar, o + i * 2);
   if(c >= 0 && c <= 63) setPal(i, c);
  }
  return;
 }
 a = evalI();
 expect(',');
 c = evalI();
 if(a < 0 || a > 15 || c < -1 || c > 63) err(5);
 if(c >= 0) setPal(a, c);
}

/* VIEW [[SCREEN](x1,y1)-(x2,y2)[,[couleur][,bordure]]] et VIEW PRINT */
static void doView(void) {
 int screen, x1, y1, x2, y2, f = -1, b = -1, t;
 double a, c;
 if(acceptTok(kPRINT)) {
  int top = 1, bot = 24;
  if(!endOfStmt()) {
   top = evalI();
   expectTok(kTO);
   bot = evalI();
  }
  if(top < 1 || bot > 24 || top > bot) err(5);
  vTop = top;
  vBot = bot;
  if(!inGraph) {
   ansi("%d;%dr", top, bot);
   ansi("%d;1H", top);
   scrRow = top;
   scrCol = 0;
  }
  return;
 }
 needGraph();
 viewOn = 0;
 vox = voy = 0;
 if(endOfStmt()) return;
 screen = acceptTok(kSCREEN);
 pair(&a, &c);
 x1 = cint(a);
 y1 = cint(c);
 expect('-');
 pair(&a, &c);
 x2 = cint(a);
 y2 = cint(c);
 if(accept(',')) {
  if(hasArg()) f = evalI();
  if(accept(',')) b = evalI();
 }
 if(x1 > x2) { t = x1; x1 = x2; x2 = t; }
 if(y1 > y2) { t = y1; y1 = y2; y2 = t; }
 if(x1 < 0 || y1 < 0 || x2 >= gw || y2 >= gh) err(5);
 if(b >= 0) rectangle(x1 - 1, y1 - 1, x2 + 1, y2 + 1, gColor(b));
 viewOn = 1;
 vx1 = x1;
 vy1 = y1;
 vx2 = x2;
 vy2 = y2;
 if(f >= 0) bar(0, 0, x2 - x1, y2 - y1, gColor(f));
 if(screen) {
  vox = x1;
  voy = y1;
 }
 glx = vox + (x2 - x1) / 2;
 gly = voy + (y2 - y1) / 2;
}

/* WINDOW [[SCREEN](x1,y1)-(x2,y2)] */
static void doWindow(void) {
 double x1, y1, x2, y2;
 needGraph();
 winOn = 0;
 if(endOfStmt()) return;
 winScr = acceptTok(kSCREEN);
 pair(&x1, &y1);
 expect('-');
 pair(&x2, &y2);
 if(x1 == x2 || y1 == y2) err(5);
 wx1 = fmin(x1, x2);
 wx2 = fmax(x1, x2);
 wy1 = fmin(y1, y2);
 wy2 = fmax(y1, y2);
 winOn = 1;
}

/* ----- COMMON et CHAIN -------------------------------------------------------- */

static void doCommon(void) {
 do {
  char k[48];
  if(!isAlpha_(nextCh())) synErr();
  readName(k);
  if(accept('(')) {
   expect(')');
   strcat(k, "()");
  }
  if(strlen(commonStr) + strlen(k) < 254) {
   strcat(commonStr, k);
   strcat(commonStr, ",");
  }
 } while(accept(','));
}

/* Ne conserve que les variables déclarées par COMMON */
static void keepCommon(void) {
 char k[48];
 Var *v, *nv;
 Arr *a, *na;
 nFields = 0;
 for(v = varList; v; v = nv) {
  nv = v->next;
  snprintf(k, sizeof k, ",%s,", v->name);
  if(!strstr(commonStr, k)) freeVar(v);
 }
 for(a = arrList; a; a = na) {
  na = a->next;
  snprintf(k, sizeof k, ",%s(),", a->name);
  if(!strstr(commonStr, k)) freeArr(a);
 }
}

static void doChain(void) {
 int merge = acceptTok(kMERGE), l = 0, i = -1, all = 0, del = 0, a = 0, b = 0;
 Str name;
 evalS(&name);
 if(accept(',')) {
  if(isDigitNext()) {
   l = parseLineNum();
   i = 0;
  }
  if(accept(',')) {
   if(peekTok() != kDELETE && nextCh() != ',') all = acceptWord("ALL");
   if(accept(',') || peekTok() == kDELETE) {
    expectTok(kDELETE);
    parseRange(&a, &b);
    del = 1;
   }
  }
 }
 if(del) {
  deleteRange(a, b);
  i = l != 0 ? 0 : -1;
 }
 if(!(all || merge)) keepCommon();
 strcpy(commonStr, ",");
 loadProgram(&name, merge);
 freeFns();
 resetRun();
 if(!nLines) stopExec = 1;
 else if(i >= 0) jumpTo(l);
 else gotoIdx(1);
}

static void helpCommand(void) {
 int k;
 for(k = 1; k <= NK; k++) {
  char b[16];
  if(!KW[k][0]) continue;
  if(outCol() + 10 > scrW) outLn();
  sprintf(b, "%-10s", KW[k]);
  outS(b);
 }
 outLn();
}

/* ----- Exécution d'une instruction -------------------------------------------- */

static void execStatement(void) {
 int c = nextCh(), t, i, n;
 double x;
 Str s;
 if(c == 0 || c == ':') return;
 if(c == '\'') {
  currPos = currLen;
  return;
 }
 if(isAlpha_(c)) {
  doLet();
  return;
 }
 t = tokAt(currPos);
 if(!t) synErr();
 skipTok();
 switch(t) {
 case kEND:
  closeAll();
  inHandler = 0;
  if(currLinePtr > 0) {
   contOk = 1;
   contPtr = currLinePtr;
   contPos = currPos;
   contJump = 0;
  }
  stopExec = 1;
  break;
 case kFOR: doFor(); break;
 case kNEXT: doNext(); break;
 case kDATA: skipData(); break;
 case kINPUT: doInput(0); break;
 case kDIM: doDim(); break;
 case kREAD: doRead(); break;
 case kLET: doLet(); break;
 case kGOTO: jumpTo(parseLineNum()); break;
 case kRUN:
  i = -1;
  if(nextCh() == '"') {
   char w[16];
   evalS(&s);
   if(accept(',')) readWord(w, sizeof w);
   loadProgram(&s, 0);
  } else if(isDigitNext()) i = parseLineNum();
  clearAll();
  if(!nLines) stopExec = 1;
  else if(i >= 0) jumpTo(i);
  else gotoIdx(1);
  break;
 case kIF: doIf(); break;
 case kRESTORE: doRestore(); break;
 case kGOSUB: pushGosub(parseLineNum()); break;
 case kRETURN: doReturn(); break;
 case kREM: case kELSE: currPos = currLen; break;
 case kSTOP:
  doBreak(currPos);
  contJump = 0;
  break;
 case kPRINT: doPrint(0); break;
 case kLIST: doList(0); break;
 case kNEW:
  freeLines();
  clearAll();
  stopExec = 1;
  break;
 case kON: doOn(); break;
 case kMOTOR: case kLOCK: case kUNLOCK: case kLCOPY: case kPCOPY: skipStmt(); break;
 case kDEF: doDef(); break;
 case kPOKE: case kOUT:
  x = evalN();
  expect(',');
  i = evalB();
  if(t == kPOKE) mem[toWord(x)] = (unsigned char)i;
  break;
 case kCONT:
  if(!contOk) err(17);
  loadLine(contPtr);
  currPos = contPos;
  jumped = contJump;
  contOk = 0;
  break;
 case kLPRINT: doPrint(-1); break;
 case kLLIST: doList(-1); break;
 case kWIDTH: doWidth(); break;
 case kTRON: tron = 1; break;
 case kTROFF: tron = 0; break;
 case kSWAP: doSwap(); break;
 case kERASE: doErase(); break;
 case kEDIT: {
  char text[2048];
  n = parseLineNum();
  if(!findLine(n, &i)) err(8);
  detok(prog[i - 1].text, text, sizeof text);
  snprintf(editBuf, sizeof editBuf, "%d %s", n, text);
  isEdit = 1;
  stopExec = 1;
  break;
 }
 case kERROR:
  i = evalI();
  if(i < 1 || i > 255) err(5);
  err(i);
  break;
 case kRESUME:
  if(!inHandler) err(20);
  inHandler = 0;
  if(acceptTok(kNEXT)) {
   loadLine(resPtr);
   currPos = resPos;
   skipStmt();
  } else {
   i = 0;
   if(isDigitNext()) i = parseLineNum();
   if(i) jumpTo(i);
   else {
    loadLine(resPtr);
    currPos = resPos;
    jumped = 1;
   }
  }
  break;
 case kDELETE: doDelete(); break;
 case kAUTO:
  autoLine = autoStep = 10;
  if(isDigitNext()) autoLine = parseLineNum();
  if(accept(',') && isDigitNext()) autoStep = parseLineNum();
  isAuto = 1;
  stopExec = 1;
  break;
 case kRENUM: doRenum(); break;
 case kDEFSTR: case kDEFINT: case kDEFSNG: case kDEFDBL: doDefType(t); break;
 case kLINE:
  if(acceptTok(kINPUT)) doInput(1);
  else doLine();
  break;
 case kWHILE: doWhile(); break;
 case kWEND: doWend(); break;
 case kWRITE: doWrite(); break;
 case kOPTION: doOption(); break;
 case kRANDOMIZE: doRandomize(); break;
 case kOPEN: doOpen(); break;
 case kCLOSE: doClose(); break;
 case kLOAD: {
  int run;
  evalS(&s);
  run = accept(',') && acceptWord("R");
  if(!run) closeAll();
  loadProgram(&s, 0);
  clearVars();
  resetRun();
  onErrLine = 0;
  contOk = 0;
  if(run && nLines) gotoIdx(1);
  else stopExec = 1;
  break;
 }
 case kMERGE:
  evalS(&s);
  loadProgram(&s, 1);
  stopExec = 1;
  break;
 case kSAVE: doSave(); break;
 case kCOLOR: doColor(); break;
 case kCLS: doCls(); break;
 case kSOUND: doSound(); break;
 case kBEEP:
  if(ttyOut) putchar(7);
  delay(250);
  break;
 case kPSET: case kPRESET: doPset(t == kPSET); break;
 case kSCREEN: doScreen(); break;
 case kKEY: doKey(); break;
 case kLOCATE: doLocate(); break;
 case kHELP: helpCommand(); break;
 case kSLEEP:
  x = 1;
  if(!endOfStmt()) x = evalN();
  renderGraph();
  fflush(stdout);
  sleepMs((x > 3600 ? 3600 : x) * 1000);
  break;
 case kMID: doMidStmt(); break;
 case kFILES: case kCAT: doFiles(); break;
 case kSYSTEM:
  terminated = 1;
  stopExec = 1;
  break;
 case kNAME: doName(); break;
 case kKILL: doKill(); break;
 case kRESET: closeAll(); break;
 case kCHAIN: doChain(); break;
 case kCOMMON: doCommon(); break;
 case kCLEAR: case kCLR:
  skipStmt();
  clearAll();
  break;
 case kFIELD: doField(); break;
 case kGET: case kPUT:
  if(nextCh() == '(' || peekTok() == kSTEP) doGraphGetPut(t == kPUT);
  else doFileGetPut(t == kPUT);
  break;
 case kLSET: case kRSET: doLRSet(t == kRSET); break;
 case kBLOAD: case kBSAVE: doBSaveLoad(t == kBLOAD); break;
 case kCALL: case kCALLS: doCall(); break;
 case kPALETTE: doPalette(); break;
 case kWAIT: doWait(); break;
 case kVIEW: doView(); break;
 case kWINDOW: doWindow(); break;
 case kTIMER: case kCOM: case kPEN: case kSTRIG:
  if(t == kSTRIG && nextCh() != '(') {
   if(!(acceptTok(kON) || acceptTok(kOFF))) synErr();
  } else doEvSet(evParse(t, 0));
  break;
 case kENVIRON: {
  char *eq;
  int l;
  evalS(&s);
  eq = strchr((char *)s.s, '=');
  if(!eq || eq == (char *)s.s) err(5);
  l = (int)(eq - (char *)s.s);
  for(i = 0; i < l; i++) s.s[i] = (unsigned char)up(s.s[i]);
  for(i = 0; i < envCnt && strncmp(envList[i], (char *)s.s, l + 1); i++);
  if(i >= 64) err(5);
  strcpy(envList[i], (char *)s.s);
  if(i == envCnt) envCnt++;
  break;
 }
 case kIOCTL:
  accept('#');
  checkFile(evalI(), ' ');
  expect(',');
  evalS(&s);
  err(5);
  break;
 case kDATE: case kTIME: doSetDateTime(t); break;
 case kPAINT: doPaint(); break;
 case kCIRCLE: doCircle(); break;
 case kDRAW:
  needGraph();
  evalS(&s);
  drawStr(&s, 0);
  break;
 case kPLAY:
  n = peekTok();
  if(n == kON || n == kOFF || n == kSTOP) doEvSet(25);
  else {
   evalS(&s);
   playStr(&s, 0);
  }
  break;
 case kCHDIR: case kMKDIR: case kRMDIR: doDir(t); break;
 case kSHELL: doShell(); break;
 default:
  /* Mot réservé connu mais mal placé, ou instruction non disponible */
  err(t <= NK && KW[t][0] ? 2 : 73);
 }
}

/* ----- Boucle d'exécution ----------------------------------------------------- */

/* Interception par ON ERROR, sinon affichage. Retourne vrai pour continuer. */
static int handleError(int e) {
 int l, i;
 char msg[160];
 while(fnDepth > 0) popFn();
 if(forceLine >= 0) l = forceLine;
 else if(stmtPtr > 0 && stmtPtr <= nLines) l = prog[stmtPtr - 1].num;
 else l = 65535;
 forceLine = -1;
 errNum = e;
 errLin = l;
 evDepth = 0;
 if(onErrLine && !inHandler && findLine(onErrLine, &i)) {
  inHandler = 1;
  resPtr = stmtPtr;
  resPos = stmtPos;
  loadLine(i);
  currPos = 0;
  return 1;
 }
 inHandler = 0;
 if(l != 65535) snprintf(msg, sizeof msg, "%s" MSG_AT_LINE "%d", errText(e), l);
 else snprintf(msg, sizeof msg, "%s", errText(e));
 screenMsg(msg);
 if(e == 2 && l != 65535 && findLine(l, &i)) {
  char text[2048];
  detok(prog[i - 1].text, text, sizeof text);
  snprintf(editBuf, sizeof editBuf, "%d %s", l, text);
  isEdit = 1;
 }
 contOk = 0;
 return 0;
}

static void execute(void) {
 int e;
 stopExec = 0;
 e = setjmp(errJmp);
 if(e && !handleError(e)) return;
 for(;;) {
  if((++pollCnt & 15) == 0) {
   pollKey();
   if(currLinePtr > 0) fireEvent();
   if(inGraph && gDirty && nowSec() - gLast > 0.25) renderGraph();
  }
  if(breakFlag) {
   breakFlag = 0;
   doBreak(currPos);
   return;
  }
  stmtPtr = currLinePtr;
  stmtPos = currPos;
  evDepth = 0;
  outF = 0;
  jumped = 0;
  execStatement();
  if(stopExec) return;
  if(!jumped) {
   int c = nextCh();
   if(c == ':') currPos++;
   else if(c == '\'' || tokAt(currPos) == kELSE) currPos = currLen;
   else if(c != 0) synErr();
  }
  if(nextCh() == 0) {
   if(currLinePtr == 0) return;
   if(currLinePtr >= nLines) {
    if(inHandler) err(19);
    closeAll();
    return;
   }
   gotoIdx(currLinePtr + 1);
  }
 }
}

/* Traitement d'une ligne tapée au clavier */
static void processLine(char *s) {
 int p = 0, code;
 long n = 0;
 ltrimz(s);
 if(!s[0]) {
  showOk = 0;
  return;
 }
 if(isDig(s[0])) {
  char tok[256];
  showOk = 0;
  while(isDig(s[p])) {
   if(n < 100000) n = n * 10 + s[p] - '0';
   p++;
  }
  if(n > 65529) {
   screenMsg(errText(2));
   showOk = 1;
   return;
  }
  if(isAuto) {
   if(s[p] == '*') memmove(s + p, s + p + 1, strlen(s + p));
   autoLine = (int)n + autoStep;
  }
  memmove(s, s + p, strlen(s + p) + 1);
  ltrimz(s);
  if(!s[0] && !findLine((int)n, NULL)) {
   screenMsg(errText(8));
   showOk = 1;
   return;
  }
  crunch(s, tok);
  code = storeLine((int)n, tok);
  if(code) screenMsg(errText(code));
  clearAll();
 } else {
  crunch(s, directLine);
  loadLine(0);
  currPos = 0;
  breakFlag = 0;
  execute();
  renderGraph();
  if(graphText() && gCol > 0) grNewLine();
 }
}

static void run(const char *file) {
 static const char *const def[11] = { "", "LIST ", "RUN\r", "LOAD\"", "SAVE\"", "CONT\r",
                                      ",\"LPT1", "TRON\r", "TROFF\r", "KEY ", "SCREEN" };
 static char lineBuf[2400];
 int i;
 initTerminal();
 for(i = 1; i <= 10; i++) strcpy(keyList[i], def[i]);
 resetPalette();
 clearAll();
 /* Comme sous DOS : 24 lignes de travail et les touches de fonction sur la 25e */
 if(ttyOut) {
  fputs("\033[2J\033[1;24r", stdout);
  keyFunction = 1;
  showFunctionKey();
  fputs("\033[1;1H", stdout);
 }
 outS("GW-BASIC Clone " VERSION);
 newLine();
 outS("Licence libre et open source MIT 2021, 2022, 2024, 2026");
 newLine();
 if(file[0]) {
  snprintf(lineBuf, sizeof lineBuf, "RUN \"%.240s\"", file);
  processLine(lineBuf);
 }
 while(!terminated) {
  char prefix[16] = "";
  if(showOk) {
   renderGraph();
   if(!graphText() && scrCol > 0) newLine();
   outF = 0;
   outS("Ok");
   outLn();
  }
  showOk = 1;
  lineBuf[0] = 0;
  if(isEdit) {
   copyz(lineBuf, editBuf, 255);
   isEdit = 0;
  } else if(isAuto) {
   sprintf(prefix, "%d%c", autoLine, findLine(autoLine, NULL) ? '*' : ' ');
   if(tty) strcpy(lineBuf, prefix);
   else scrWrite(prefix, (int)strlen(prefix));
  }
  if(!editLine(lineBuf)) {
   newLine();
   isAuto = 0;
   showOk = 0;
   continue;
  }
  if(isAuto && prefix[0]) {
   if(!tty && lineBuf[0]) {
    char t[2500];
    snprintf(t, sizeof t, "%s%s", prefix, lineBuf);
    copyz(lineBuf, t, 255);
   }
   /* Une ligne vide termine la numérotation automatique */
   size_t l = strlen(lineBuf);
   while(l && lineBuf[l - 1] == ' ') l--;
   if(!l || (tty && l < strlen(prefix) && !strncmp(lineBuf, prefix, l))) {
    isAuto = 0;
    continue;
   }
  }
  processLine(lineBuf);
 }
 quit();
}

int main(int argc, char **argv) {
 const char *first = argc > 1 ? argv[1] : "";
 if(!strcmp(first, "/?") || !strcmp(first, "--help") || !strcmp(first, "-h")) {
  puts("GWBASIC : Cette commande permet de lancer l'interpréteur de GWBASIC.\n");
  puts("Syntaxe : GWBASIC [fichier]\n");
  puts(" fichier   Ce paramètre permet d'indiquer le nom du fichier BASIC.");
  return 0;
 }
 if(!strcmp(first, "--version")) {
  puts("GWBASIC " VERSION " - Clone C de corail, MS-DOS-0, GWBASIC-0");
  puts("Licence MIT\n");
  puts("Écrit par Sylvain Maltais");
  return 0;
 }
 run(argc > 1 ? argv[argc - 1] : "");
 return 0;
}
