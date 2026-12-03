/*
 * busqueda_estudiantes.c - Septima Entrega (Practica 7) + registro anonimo de
 * intereses vocacionales
 * Nivel: AVANZADO (incluye todo lo del Basico y del Intermedio)
 *
 * El programa:
 *   1. Guarda los nombres de 5 estudiantes (datos FICTICIOS) en un arreglo de
 *      cadenas y, en un arreglo paralelo, la linea que cada uno quisiera
 *      explorar primero (1 a 4).
 *   2. Muestra un ranking de lineas segun cuantos estudiantes la eligieron.
 *   3. Permite buscar nombres (sin distinguir mayusculas) hasta escribir "salir".
 *      Si el nombre existe, muestra su posicion y la linea que eligio, siempre
 *      como SUGERENCIA para explorar, nunca como diagnostico.
 *
 * Lineas: 1 Desarrollo de Software | 2 Redes y Seguridad
 *         3 Datos e IA             | 4 Gestion y TI
 *
 * Nota: los textos van sin tildes ni enie a proposito, para que la consola de
 * Windows no muestre simbolos raros. Por la misma razon la comparacion sin
 * distinguir mayusculas solo cubre letras ASCII: "pedro" encuentra "Pedro", pero
 * "maria" NO encuentra "Maria" con tilde (tolower no entiende tildes).
 *
 * Verificacion con sanitizers (lo pide el enunciado):
 *   gcc -g -Wall -Wextra -fsanitize=address,undefined -o busqueda busqueda_estudiantes.c
 *
 * ---------------------------------------------------------------------------
 * DECISIONES DE DISENO
 *
 * Tamano de cada fila (NOMBRE_MAX = 30): un nombre de pila con uno o dos
 * apellidos rara vez pasa de 25 caracteres. 30 deja 29 letras utiles mas el
 * '\0' final que toda cadena en C necesita. El arreglo es 5 filas x 30 columnas.
 *
 * Por que fgets y no scanf("%s"):
 *  - fgets recibe el tamano maximo, asi que NUNCA escribe fuera del arreglo;
 *    scanf("%s") no tiene limite y un nombre largo desborda la memoria.
 *  - fgets lee la linea completa, incluidos los espacios ("Ana Maria");
 *    scanf("%s") se detiene en el primer espacio y deja el resto en el buffer,
 *    que contaminaria la siguiente lectura.
 *  - fgets permite detectar la entrada vacia (solo Enter); scanf("%s") se
 *    quedaria esperando.
 *
 * Por que strcmp y no ==: las cadenas son arreglos; "a == b" compara las
 * DIRECCIONES de memoria de los arreglos, no su contenido, y dos nombres
 * iguales en arreglos distintos darian "diferentes". strcmp compara caracter por
 * caracter y devuelve 0 cuando son iguales.
 *
 * Por que comparar_sin_mayusculas: strcmp distingue "Pedro" de "pedro". La
 * funcion copia ambas cadenas pasandolas por tolower y recien ahi usa strcmp.
 * Se copia (en vez de modificar) para NO alterar los nombres guardados.
 *
 * Nombres demasiado largos: se RECHAZAN en lugar de recortarlos en silencio.
 * Recortar podria hacer que dos nombres distintos parezcan iguales.
 *
 * Nombres repetidos: dos personas pueden llamarse igual, asi que se ACEPTAN
 * (con aviso) y la busqueda lista todas las coincidencias, cada una con su
 * posicion y su linea.
 *
 * "salir" esta reservado como comando, por eso no se acepta como nombre.
 *
 * Ranking: conteo[4] cuenta estudiantes por linea y se ordena con burbuja (solo
 * 4 elementos). La comparacion es estricta (<), asi que ante un empate las
 * lineas conservan su orden original y se muestran con el MISMO puesto: el
 * programa no inventa un ganador cuando no lo hay.
 *
 * TABLA DE PRUEBAS (datos ficticios)
 * Registro: Juan(1) Maria(2) Pedro(3) Ana(3) Luis(4) -> Datos e IA 2 votos; las
 * otras tres 1 voto, en empate.
 *
 * Tipo       | Entrada                          | Resultado esperado
 * -----------+----------------------------------+------------------------------
 * Normal     | buscar: Pedro                    | esta, posicion 3, Datos e IA
 * Normal     | buscar: Carlos                   | no esta en la lista
 * Normal     | buscar: pedro                    | esta (sin distinguir mayusculas)
 * Limite     | buscar: Juan                     | esta en la PRIMERA posicion (1)
 * Limite     | buscar: Luis                     | esta en la ULTIMA posicion (5)
 * Limite     | nombre de 29 letras al registrar | aceptado (llena la fila justo)
 * Limite     | nombre de 30 letras              | rechazado: demasiado largo
 * Invalido   | buscar: (solo Enter)             | aviso de entrada vacia, repite
 * Invalido   | buscar: nombre de 40 letras      | aviso de demasiado largo, repite
 * Invalido   | registrar nombre vacio           | rechazado, repite
 * Invalido   | registrar "salir"                | rechazado (palabra reservada)
 * Invalido   | linea 0, 5, x, 2.5, vacia        | rechazadas, repite hasta 1-4
 * Espacios   | buscar: "  Ana  "                | se recortan; esta, posicion 4
 * Espacios   | registrar "Ana Maria"            | aceptado (fgets conserva el espacio)
 * Repetido   | registrar "juan" tras "Juan"     | aviso; se acepta; la busqueda
 *            |                                  | muestra las dos coincidencias
 * Fin        | buscar: SALIR                    | termina (sin distinguir mayusculas)
 * Fin        | cierre de entrada (EOF)          | termina sin bucle infinito
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define NUM_ESTUDIANTES 5
#define NUM_LINEAS 4
#define NOMBRE_MAX 30

static const char *NOMBRES_LINEAS[NUM_LINEAS] = {
    "Desarrollo de Software", "Redes y Seguridad", "Datos e IA", "Gestion y TI"
};

/* ======================= Lectura y validacion ============================ */

/* Si la entrada se cierra (EOF), repetir la pregunta seria un bucle infinito. */
static void salir_por_fin_de_entrada(void)
{
    printf("\nSe cerro la entrada de datos. Fin del programa.\n");
    exit(1);
}

/* Lee UNA linea con fgets (maximo tam-1 caracteres) y le quita el '\n'.
 * Devuelve 1 si la linea cupo completa y 0 si era demasiado larga (en ese caso
 * descarta el resto para que no se "pegue" en la siguiente lectura). */
static int leer_linea(char *destino, int tam)
{
    size_t len;
    int c;

    if (fgets(destino, tam, stdin) == NULL) {
        salir_por_fin_de_entrada();
    }
    len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        destino[len - 1] = '\0';
        return 1;                       /* la linea cupo completa */
    }

    /* No hay '\n': o la linea era mas larga que el arreglo, o es la ultima linea
     * sin Enter. Se mira el siguiente caracter para distinguirlo. */
    c = getchar();
    if (c == EOF || c == '\n') {
        return 1;                       /* la linea cupo justo */
    }
    while (c != '\n' && c != EOF) {     /* descarta el sobrante hasta el Enter */
        c = getchar();
    }
    return 0;                           /* demasiado larga */
}

/* Quita espacios al inicio y al final, en el mismo arreglo. */
static void recortar(char *s)
{
    size_t ini = 0, fin = strlen(s);

    while (s[ini] != '\0' && isspace((unsigned char)s[ini])) {
        ini++;
    }
    while (fin > ini && isspace((unsigned char)s[fin - 1])) {
        fin--;
    }
    memmove(s, s + ini, fin - ini);
    s[fin - ini] = '\0';
}

/* Copia orig a dest pasando cada caracter por tolower. El limite tam evita
 * escribir fuera de dest. */
static void a_minusculas(char *dest, const char *orig, size_t tam)
{
    size_t i = 0;

    while (orig[i] != '\0' && i < tam - 1) {
        dest[i] = (char)tolower((unsigned char)orig[i]);
        i++;
    }
    dest[i] = '\0';
}

/* Como strcmp pero sin distinguir mayusculas: 0 si son iguales.
 * Las cadenas que llegan aqui ya estan limitadas a NOMBRE_MAX - 1 caracteres
 * por la validacion de lectura, asi que las copias nunca se truncan. */
static int comparar_sin_mayusculas(const char *a, const char *b)
{
    char ma[NOMBRE_MAX], mb[NOMBRE_MAX];

    a_minusculas(ma, a, sizeof ma);
    a_minusculas(mb, b, sizeof mb);
    return strcmp(ma, mb);
}

/* Pide un nombre valido: no vacio, no demasiado largo y no reservado.
 * while porque los intentos los decide el usuario (repite MIENTRAS sea invalido). */
static void leer_nombre(char *destino)
{
    int valido = 0;

    while (!valido) {
        if (!leer_linea(destino, NOMBRE_MAX)) {
            printf("  -> Nombre demasiado largo (maximo %d caracteres). Intenta de nuevo.\n",
                   NOMBRE_MAX - 1);
            printf("  Nombre: ");
            continue;
        }
        recortar(destino);
        if (destino[0] == '\0') {
            printf("  -> El nombre no puede estar vacio. Intenta de nuevo.\n");
        } else if (comparar_sin_mayusculas(destino, "salir") == 0) {
            printf("  -> \"salir\" es un comando del programa. Usa otro nombre.\n");
        } else {
            valido = 1;
        }
        if (!valido) {
            printf("  Nombre: ");
        }
    }
}

/* Pide la linea (1 a 4) con bucle de validacion. Devuelve el numero. */
static int leer_linea_interes(void)
{
    char texto[NOMBRE_MAX];
    char *fin;
    long v = 0;
    int valido = 0;

    while (!valido) {
        printf("  Linea que le gustaria explorar primero [1-%d]: ", NUM_LINEAS);
        if (!leer_linea(texto, sizeof texto)) {
            printf("  -> Entrada demasiado larga.\n");
            continue;
        }
        recortar(texto);
        v = strtol(texto, &fin, 10);
        /* fin == texto: no habia ningun numero; *fin != '\0': sobraron
         * caracteres (como en "2.5" o "3x"). */
        if (fin == texto || *fin != '\0' || v < 1 || v > NUM_LINEAS) {
            printf("  -> Escribe un numero entero entre 1 y %d.\n", NUM_LINEAS);
        } else {
            valido = 1;
        }
    }
    return (int)v;
}

/* ============================ Registro =================================== */

static void registrar_estudiantes(char nombres[][NOMBRE_MAX], int lineas[])
{
    int i, k, repetido;

    printf("Ingrese los nombres de %d estudiantes (use nombres ficticios) y la linea\n"
           "que a cada uno le gustaria explorar primero:\n", NUM_ESTUDIANTES);
    for (k = 0; k < NUM_LINEAS; k++) {
        printf("  %d) %s\n", k + 1, NOMBRES_LINEAS[k]);
    }

    /* for: el numero de estudiantes se CONOCE (5) y el indice i es a la vez la
     * posicion en el arreglo de nombres y en el arreglo paralelo de lineas. */
    for (i = 0; i < NUM_ESTUDIANTES; i++) {
        printf("\n%d. Nombre: ", i + 1);
        leer_nombre(nombres[i]);

        /* Aviso (no error) si el nombre ya existe: ver "Nombres repetidos". */
        repetido = 0;
        for (k = 0; k < i && !repetido; k++) {
            if (comparar_sin_mayusculas(nombres[k], nombres[i]) == 0) {
                repetido = 1;
                printf("  (Ya hay un nombre igual en la posicion %d; se guarda como "
                       "otra persona.)\n", k + 1);
            }
        }

        lineas[i] = leer_linea_interes();
    }
}

/* ============================ Ranking ==================================== */

static void mostrar_ranking(const int lineas[])
{
    int conteo[NUM_LINEAS] = {0};
    int orden[NUM_LINEAS];
    int i, j, tmp, puesto = 1;

    /* Un contador por linea: la linea n vive en conteo[n - 1]. */
    for (i = 0; i < NUM_ESTUDIANTES; i++) {
        conteo[lineas[i] - 1]++;
    }

    /* orden[] guarda los indices de las lineas; se ordena orden[], no conteo[],
     * para saber a que linea pertenece cada cantidad. */
    for (i = 0; i < NUM_LINEAS; i++) {
        orden[i] = i;
    }
    for (i = 0; i < NUM_LINEAS - 1; i++) {            /* burbuja, mayor primero */
        for (j = 0; j < NUM_LINEAS - 1 - i; j++) {
            if (conteo[orden[j]] < conteo[orden[j + 1]]) {   /* < estricto: estable */
                tmp = orden[j];
                orden[j] = orden[j + 1];
                orden[j + 1] = tmp;
            }
        }
    }

    printf("\n===== RANKING DE LINEAS (cuantos eligieron cada una) =====\n");
    for (i = 0; i < NUM_LINEAS; i++) {
        /* Empate: si tiene el mismo conteo que la anterior, comparte el puesto. */
        if (i > 0 && conteo[orden[i]] < conteo[orden[i - 1]]) {
            puesto = i + 1;
        }
        printf("  %d. %-24s %d estudiante%s\n", puesto, NOMBRES_LINEAS[orden[i]],
               conteo[orden[i]], conteo[orden[i]] == 1 ? "" : "s");
    }
    printf("Es solo el conteo de este grupo para explorar; NO es un diagnostico "
           "ni una decision.\n");
}

/* ============================ Busqueda =================================== */

/* Recorre toda la lista (no se detiene en la primera coincidencia, porque puede
 * haber nombres repetidos). */
static void buscar_nombre(const char *buscado, char nombres[][NOMBRE_MAX],
                          const int lineas[])
{
    int i, encontrados = 0;

    for (i = 0; i < NUM_ESTUDIANTES; i++) {
        if (comparar_sin_mayusculas(nombres[i], buscado) == 0) {
            encontrados++;
            if (encontrados == 1) {
                printf("%s esta en la lista.\n", buscado);
            }
            printf("  - Posicion %d. Linea que eligio para explorar primero: %s "
                   "(sugerencia, no diagnostico).\n",
                   i + 1, NOMBRES_LINEAS[lineas[i] - 1]);
        }
    }
    if (encontrados == 0) {
        printf("%s no esta en la lista.\n", buscado);
    } else if (encontrados > 1) {
        printf("  (Hay %d personas con ese nombre.)\n", encontrados);
    }
}

/* ============================== main ===================================== */

int main(void)
{
    char nombres[NUM_ESTUDIANTES][NOMBRE_MAX];
    int lineas[NUM_ESTUDIANTES];
    char entrada[NOMBRE_MAX];
    int seguir = 1;

    printf("==== SEPTIMA ENTREGA: BUSCADOR + INTERESES VOCACIONALES ====\n\n");

    registrar_estudiantes(nombres, lineas);
    mostrar_ranking(lineas);

    printf("\n===== BUSQUEDA =====\n");

    /* do-while: la pregunta de busqueda debe hacerse AL MENOS UNA VEZ y repetirse
     * hasta que el usuario escriba salir. */
    do {
        printf("\nIngrese un nombre a buscar (o escriba salir): ");
        if (!leer_linea(entrada, sizeof entrada)) {
            printf("Ese texto es demasiado largo (maximo %d caracteres): ningun "
                   "nombre de la lista es tan largo.\n", NOMBRE_MAX - 1);
            continue;   /* en un do-while salta a la condicion: seguir sigue en 1 */
        }
        recortar(entrada);

        if (entrada[0] == '\0') {
            printf("No escribiste nada. Escribe un nombre o salir.\n");
        } else if (comparar_sin_mayusculas(entrada, "salir") == 0) {
            seguir = 0;
        } else {
            buscar_nombre(entrada, nombres, lineas);
        }
    } while (seguir);

    printf("\nGracias por usar el buscador. Recuerda: las lineas son para explorar, "
           "no para decidir.\n");
    return 0;
}
