/*
 * patron_exploracion.c - Sexta Entrega (Practica 6) + mapa de exploracion vocacional
 * Nivel: AVANZADO (incluye todo lo del Basico y del Intermedio)
 *
 * Flujo del programa:
 *   1. Pide N y lo valida (entero positivo).
 *   2. Sexta Entrega: imprime el patron numerico (1 / 22 / 333 ...).
 *   3. Intermedio: dibuja la "regla de interes" de N asteriscos para cada linea.
 *   4. Avanzado: pide un puntaje de 0 a N por linea y dibuja el mapa de
 *      exploracion con un triangulo cuyo tamano es ese puntaje.
 *
 * Lineas: 1 Desarrollo de Software | 2 Redes y Seguridad
 *         3 Datos e IA             | 4 Gestion y TI
 *
 * Nota: los textos van sin tildes ni enie a proposito, para que la consola de
 * Windows no muestre simbolos raros.
 *
 * ---------------------------------------------------------------------------
 * POR QUE N TIENE TOPE (N_MAX = 9)
 * El enunciado habla del "digito i". A partir de i = 10 el numero ocupa dos
 * caracteres y el patron deja de verse como el del ejemplo. Ademas el mapa
 * dibuja hasta 4 triangulos de N filas y con N grande no cabria en pantalla.
 * Si se necesita un N mayor, basta cambiar la constante N_MAX.
 * ---------------------------------------------------------------------------
 *
 * RELACION PROPUESTA ENTRE N Y EL "NIVEL DE INTERES" (Nivel Intermedio)
 * N es la ESCALA de interes: el puntaje maximo que se le puede dar a una linea.
 * Los N asteriscos de cada linea son una "regla" vacia: una barra llena
 * significa "me atrae al maximo". Es igual para las 4 lineas porque todavia no
 * se ha preguntado nada: es la vara contra la cual se mide el puntaje real
 * (que se pide despues). Asi el patron numerico, la regla y el mapa final usan
 * la misma N y quedan coherentes: el triangulo de una linea con puntaje N tiene
 * exactamente las N filas de la Sexta Entrega.
 *
 * TABLA DE PRUEBAS / TRAZA
 * N (validacion):
 *   N = 0, -3, abc, 2.5, 10  -> rechazados, se vuelve a preguntar
 *   N = 1  (limite inferior) -> patron: "1"; regla: "*" en cada linea;
 *                               puntajes posibles: 0 o 1
 *   N = 3  -> traza del patron:
 *               i=1: j=1            -> 1
 *               i=2: j=1,2          -> 22
 *               i=3: j=1,2,3        -> 333
 *   N = 5  -> 1 / 22 / 333 / 4444 / 55555 (ejemplo del enunciado)
 *   N = 9  (limite superior) -> filas hasta 999999999
 * Puntajes por linea (con N = 5):
 *   puntaje 0 (limite inferior) -> solo nombre + "(sin figura: puntaje 0)"
 *   puntaje 5 (maximo posible)  -> triangulo de 5 filas: * / ** / *** / **** / *****
 *   puntaje 1                   -> un solo asterisco
 *   puntaje 6, -1, x            -> rechazados, se vuelve a preguntar
 * Todos los puntajes en 0 -> se dibujan los 4 nombres sin figuras y se avisa que
 *                            no hay una linea destacada (sin romper el programa)
 */

#include <stdio.h>
#include <stdlib.h>

#define NUM_LINEAS 4
#define N_MAX 9

static const char *NOMBRES[NUM_LINEAS + 1] = {
    "", "Desarrollo de Software", "Redes y Seguridad", "Datos e IA", "Gestion y TI"
};

/* ======================= Lectura y validacion ============================ */

/* Descarta lo que quede en la linea para que un dato invalido no se "pegue"
 * en la siguiente lectura. */
static void limpiar_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Si la entrada se cierra (EOF), repetir la pregunta seria un bucle infinito. */
static void salir_por_fin_de_entrada(void)
{
    printf("\nSe cerro la entrada de datos. Fin del programa.\n");
    exit(1);
}

/* 1 si despues del dato solo habia espacios hasta el Enter; asi se rechazan
 * entradas a medias como "2.5" o "5abc" cuando se espera un entero. */
static int fin_de_linea_limpio(void)
{
    int c = getchar();
    while (c == ' ' || c == '\t') {
        c = getchar();
    }
    if (c == '\n' || c == EOF) {
        return 1;
    }
    limpiar_buffer();
    return 0;
}

/* Lee un entero. Devuelve 1 si lo escrito era un entero limpio, 0 si no. */
static int leer_numero(int *n)
{
    int r = scanf("%d", n);

    if (r == EOF) {
        salir_por_fin_de_entrada();
    }
    if (r != 1) {
        limpiar_buffer();
        return 0;
    }
    return fin_de_linea_limpio();
}

/* Bucle de validacion de N. while porque el numero de intentos lo decide el
 * usuario: se repite MIENTRAS el dato sea invalido. */
static int leer_N(void)
{
    int n = 0;
    int valido = 0;

    while (!valido) {
        printf("Ingrese un numero entero positivo N (1 a %d): ", N_MAX);
        if (!leer_numero(&n)) {
            printf("  -> Eso no es un numero entero. Ejemplo: 5.\n");
        } else if (n <= 0) {
            printf("  -> N debe ser un entero positivo (mayor que 0).\n");
        } else if (n > N_MAX) {
            printf("  -> N no puede pasar de %d (ver comentario sobre N_MAX).\n", N_MAX);
        } else {
            valido = 1;
        }
    }
    return n;
}

/* Puntaje de una linea, de 0 a N (la escala). Mismo patron de validacion. */
static int leer_puntaje(const char *linea, int n)
{
    int p = 0;
    int valido = 0;

    while (!valido) {
        printf("  Interes en %s (0 a %d): ", linea, n);
        if (leer_numero(&p) && p >= 0 && p <= n) {
            valido = 1;
        } else {
            printf("  -> Escribe un numero entero entre 0 y %d.\n", n);
        }
    }
    return p;
}

/* ===================== Sexta Entrega: patron numerico ==================== */

static void imprimir_patron_numerico(int n)
{
    int i;   /* FILA: va de 1 a N; es tambien el digito que se imprime */
    int j;   /* COLUMNA: cuenta cuantas veces ya se imprimio el digito i */

    printf("\n--- Patron numerico (Sexta Entrega) ---\n");

    /* Nivel 1 (externo): for, porque el numero de filas se CONOCE de antemano (N)
     * y hay un contador natural. i representa la fila Y el digito de esa fila. */
    for (i = 1; i <= n; i++) {

        /* j se REINICIA a 1 en cada fila. Si no se reiniciara, la fila 2 empezaria
         * donde termino la fila 1 y el patron saldria mal. */
        j = 1;

        /* Nivel 2 (interno): while, porque las repeticiones dependen de una
         * CONDICION que cambia con la fila (j <= i): la fila 1 repite 1 vez, la
         * fila 2 repite 2 veces, etc. Cada vuelta imprime una copia del digito i. */
        while (j <= i) {
            printf("%d", i);
            j++;                   /* sin este incremento seria un bucle infinito */
        }

        printf("\n");              /* cierra la fila antes de pasar a la siguiente */
    }
}

/* ===================== Intermedio: regla de interes ====================== */

static void imprimir_regla_interes(int n)
{
    int linea;   /* FILA del dibujo: una por cada linea de profundizacion */
    int k;       /* COLUMNA: cada asterisco de la regla (N en total) */

    printf("\n--- Regla de interes (escala de 0 a %d) ---\n", n);

    /* Nivel 1: for, porque las lineas son siempre 4 (conocido). */
    for (linea = 1; linea <= NUM_LINEAS; linea++) {
        printf("%-24s", NOMBRES[linea]);

        /* Nivel 2: for, porque cada linea lleva exactamente N asteriscos
         * (conocido, igual para todas). k es la columna y nace en 1 en cada linea
         * porque el for la reinicia solo. */
        for (k = 1; k <= n; k++) {
            printf("*");
        }
        printf("\n");
    }
}

/* ===================== Avanzado: mapa de exploracion ===================== */

static void pedir_puntajes(int pts[], int n)
{
    int linea;

    printf("\n--- Tu interes por linea ---\n");
    printf("0 = nada ... %d = me atrae al maximo\n", n);

    /* for: se pregunta una vez por cada una de las 4 lineas (conocido). */
    for (linea = 1; linea <= NUM_LINEAS; linea++) {
        pts[linea] = leer_puntaje(NOMBRES[linea], n);
    }
}

static void dibujar_mapa(const int pts[])
{
    int linea;   /* nivel 1: una "seccion" del mapa por cada linea */
    int fila;    /* nivel 2: fila del triangulo, de 1 hasta el puntaje */
    int col;     /* nivel 3: asteriscos de esa fila (tantos como el numero de fila) */

    printf("\n===== MAPA DE EXPLORACION VOCACIONAL =====\n");

    /* Nivel 1: for, 4 lineas (conocido). */
    for (linea = 1; linea <= NUM_LINEAS; linea++) {
        printf("\n%d) %s  (puntaje %d)\n", linea, NOMBRES[linea], pts[linea]);

        /* Puntaje 0: no hay triangulo que dibujar. Sin este if, los for de abajo
         * simplemente no se ejecutarian, pero asi el mapa lo dice explicitamente
         * en vez de dejar un hueco que parezca un error. */
        if (pts[linea] == 0) {
            printf("   (sin figura: puntaje 0)\n");
        } else {
            /* Nivel 2: for, el numero de filas es el puntaje (conocido). */
            for (fila = 1; fila <= pts[linea]; fila++) {
                printf("   ");
                /* Nivel 3: for, la fila f lleva f asteriscos -> triangulo
                 * creciente (misma logica fila-columna de la Sexta Entrega). */
                for (col = 1; col <= fila; col++) {
                    printf("*");
                }
                printf("\n");
            }
        }
    }
}

/* Resume sin cerrar la conclusion: nombra TODAS las lineas que empatan en el
 * puntaje mas alto (no elige una por orden de lista). */
static void resumir_mapa(const int pts[])
{
    int i, max = 0, cuantas = 0, impresas = 0;

    for (i = 1; i <= NUM_LINEAS; i++) {
        if (pts[i] > max) {
            max = pts[i];
        }
    }

    printf("\n===== LECTURA DEL MAPA =====\n");
    if (max == 0) {
        printf("Pusiste 0 en todas las lineas, y esta bien: aun no hay una "
               "senal. Explora un poco cada una y vuelve a intentarlo.\n");
        return;
    }

    for (i = 1; i <= NUM_LINEAS; i++) {
        if (pts[i] == max) {
            cuantas++;
        }
    }
    if (cuantas == 1) {
        printf("La figura mas grande es la de: ");
    } else {
        printf("Hay varias figuras igual de grandes: ");
    }
    for (i = 1; i <= NUM_LINEAS; i++) {
        if (pts[i] == max) {
            impresas++;
            printf("%s%s", NOMBRES[i], (impresas < cuantas) ? " y " : "");
        }
    }
    printf(".\nEs un punto de partida para explorar, NO un diagnostico.\n");
}

/* ============================== main ===================================== */

int main(void)
{
    int n;
    int pts[NUM_LINEAS + 1] = {0};

    printf("==== SEXTA ENTREGA: PATRON NUMERICO + MAPA VOCACIONAL ====\n\n");

    n = leer_N();
    imprimir_patron_numerico(n);
    imprimir_regla_interes(n);
    pedir_puntajes(pts, n);
    dibujar_mapa(pts);
    resumir_mapa(pts);

    return 0;
}
