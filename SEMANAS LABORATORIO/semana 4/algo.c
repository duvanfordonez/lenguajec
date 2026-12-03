/*
 * algo.c - Explorador de linea de profundizacion (primer semestre)
 * Nivel: AVANZADO (incluye todo lo del Basico y del Intermedio)
 *
 * Idea general: el programa NO diagnostica. Con el promedio y tres preguntas
 * cortas calcula un puntaje por linea y sugiere por donde EXPLORAR primero.
 *
 * Lineas: 1 Desarrollo de Software | 2 Redes y Seguridad
 *         3 Datos e IA             | 4 Gestion y TI
 *
 * Nota: los textos van sin tildes ni enie a proposito, para que la consola de
 * Windows no muestre simbolos raros.
 *
 * ---------------------------------------------------------------------------
 * POR QUE NO USE switch PARA CLASIFICAR EL PROMEDIO (Nivel Intermedio)
 * switch solo compara VALORES EXACTOS de tipo entero o caracter. El promedio
 * es un double continuo (3.87, 4.01, ...) y se clasifica por RANGOS. Con switch
 * tendria que listar cada valor posible, lo cual es imposible con decimales.
 * if - else if - else evalua condiciones relacionales (>=) de arriba hacia
 * abajo, asi que cada rama solo necesita su limite inferior.
 * ---------------------------------------------------------------------------
 *
 * TABLA DE PRUEBAS (cada linea: entradas en orden -> resultado esperado)
 * Tipo      | Entradas                                   | Resultado esperado
 * ----------+--------------------------------------------+------------------------------
 * 1 Normal  | 4.2, A, S, P, menu 1, sub 1, menu 0        | Alto; sugerida: Desarrollo (2 pts, Datos 1)
 * 2 Limite  | 0.0, C, N, menu 0                          | Por reforzar + mensaje tutorias;
 *           |                                            | EMPATE Datos e IA / Gestion y TI
 * 3 Limite  | 5.0, D, N, G, menu 0                       | Sobresaliente; sugerida: Gestion y TI
 * 4 Limite  | 3.0, B, S, menu 0                          | Aprobatorio; EMPATE Redes / Datos
 * 5 Invalida| 5.1, -1, abc, 4,5, luego 4.5, A, S, D      | rechaza las 4 primeras y pide de
 *           |                                            | nuevo; sugerida: Datos e IA
 * 6 Invalida| 2.9, Z, 7, b, N, R, menu 0                 | Q1 invalida 2 veces, acepta 'b'
 *           |                                            | (minuscula); sugerida: Redes
 * 7 Invalida| 4.0, A, Q, S, P, menu 9, x, 1, sub 7,      | Q2 invalida; menu y submenu
 *           | menu 1, sub 2, menu 4, sub 3, menu 0       | invalidos caen en default
 * 8 Invalida| 4.0, AB, A, S, P, menu 0                   | "AB" se rechaza (mas de un caracter)
 * 9 Empate  | 4.0, A, N, menu 0                          | Q3 no se pregunta; EMPATE
 *           |                                            | Desarrollo / Gestion
 * 10 Fin    | 4.0 y se cierra la entrada (EOF)           | termina sin ciclo infinito
 */

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define NUM_LINEAS 4

/* Indice 0 sin usar: asi la linea 1 vive en la posicion 1 (mas natural). */
static const char *NOMBRES[NUM_LINEAS + 1] = {
    "", "Desarrollo de Software", "Redes y Seguridad", "Datos e IA", "Gestion y TI"
};

/* ======================= Lectura y validacion ============================ */

/* Descarta lo que quede en la linea. Evita que un dato invalido se "pegue" y
 * se lea de nuevo en la siguiente pregunta. */
static void limpiar_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Si la entrada se cerro (EOF), repetir la pregunta seria un ciclo infinito;
 * por eso terminamos de forma ordenada. */
static void salir_por_fin_de_entrada(void)
{
    printf("\nSe cerro la entrada de datos. Fin del programa.\n");
    exit(1);
}

/* Devuelve 1 si despues del dato solo habia espacios hasta el Enter.
 * Asi rechazamos cosas como "4.5abc" o "AB" en vez de aceptarlas a medias. */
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

/* Promedio entre 0.0 y 5.0. Se repite la pregunta hasta que sea valido
 * (validacion adicional del nivel avanzado). */
static double leer_promedio(void)
{
    double p;
    int r;

    while (1) {
        printf("Ingresa tu promedio (0.0 a 5.0, usa punto decimal): ");
        r = scanf("%lf", &p);
        if (r == EOF) {
            salir_por_fin_de_entrada();
        }
        if (r == 1) {
            if (!fin_de_linea_limpio()) {
                r = 0;
            }
        } else {
            limpiar_buffer();
        }

        if (r != 1) {
            printf("  -> Eso no es un numero valido (ejemplo: 4.2).\n");
        } else if (!(p >= 0.0 && p <= 5.0)) {
            /* Se escribe asi (y no p < 0 || p > 5) para tambien rechazar "nan". */
            printf("  -> El promedio debe estar entre 0.0 y 5.0.\n");
        } else {
            return p;
        }
    }
}

/* Entero para los menus. Devuelve -1 si lo escrito no es un numero; asi el
 * default del switch maneja TODA entrada invalida en un solo lugar. */
static int leer_entero(const char *mensaje)
{
    int n;
    int r;

    printf("%s", mensaje);
    r = scanf("%d", &n);
    if (r == EOF) {
        salir_por_fin_de_entrada();
    }
    if (r != 1) {
        limpiar_buffer();
        return -1;
    }
    if (!fin_de_linea_limpio()) {
        return -1;
    }
    return n;
}

/* Un solo caracter. Si el usuario escribe mas de uno devuelve '?', que
 * ninguna pregunta acepta como respuesta. */
static char leer_caracter(void)
{
    char c;

    if (scanf(" %c", &c) != 1) {
        salir_por_fin_de_entrada();
    }
    if (!fin_de_linea_limpio()) {
        return '?';
    }
    return c;
}

/* Repite la pregunta hasta que la respuesta este en "validas" (ej. "SN").
 * toupper aqui evita duplicar la lectura para mayusculas y minusculas. */
static char leer_opcion(const char *validas)
{
    char c;
    const char *p;

    while (1) {
        c = (char)toupper((unsigned char)leer_caracter());
        for (p = validas; *p != '\0'; p++) {
            if (*p == c) {
                return c;
            }
        }
        printf("  -> Respuesta invalida. Opciones: %s. Intenta de nuevo: ", validas);
    }
}

/* ===================== Promedio: clasificacion =========================== */

static void mostrar_clasificacion(double p)
{
    /* if - else if - else: son RANGOS ordenados de mayor a menor, y el primero
     * que se cumple gana (ver explicacion de por que no hay switch). */
    if (p >= 4.5) {
        printf("Clasificacion de tu promedio: Sobresaliente\n");
    } else if (p >= 4.0) {
        printf("Clasificacion de tu promedio: Alto\n");
    } else if (p >= 3.0) {
        printf("Clasificacion de tu promedio: Aprobatorio\n");
    } else {
        printf("Clasificacion de tu promedio: Por reforzar\n");
    }
}

/* ======================= Preguntas vocacionales ========================== */

/* Pregunta 1: cuatro opciones de letra, una por linea.
 * Se usa switch (y no una cadena de if) porque se compara UN solo caracter
 * contra valores exactos. Se convierte a mayuscula ANTES del switch: asi 'a' y
 * 'A' comparten la misma logica sin duplicar casos (mini-reto 5).
 * El default maneja letras invalidas y hace que se repita la pregunta. */
static char pregunta_actividad(int pts[])
{
    char q1;
    int valida;

    printf("\nPREGUNTA 1 - Que actividad te atrae mas?\n");
    printf("  A) Crear programas o aplicaciones\n");
    printf("  B) Lograr que redes y sistemas funcionen y esten protegidos\n");
    printf("  C) Encontrar patrones en datos para tomar decisiones\n");
    printf("  D) Organizar equipos y proyectos de tecnologia\n");

    do {
        printf("Tu respuesta [A/B/C/D]: ");
        q1 = (char)toupper((unsigned char)leer_caracter());
        valida = 1;
        switch (q1) {
            case 'A': pts[1]++; break;
            case 'B': pts[2]++; break;
            case 'C': pts[3]++; break;
            case 'D': pts[4]++; break;
            default:
                valida = 0;
                printf("  -> Respuesta invalida. Elige A, B, C o D.\n");
        }
    } while (!valida);

    return q1;
}

/* ================== Contenido de cada linea (una funcion c/u) ============ */
/* Cada funcion recibe la opcion del submenu y la resuelve con su propio switch.
 * Ese switch se ejecuta DENTRO de un case del menu principal: es el switch
 * anidado. El case 0 y el default evitan quedarse en silencio. */

static void linea_desarrollo(int sub)
{
    switch (sub) {
        case 1:
            printf("\nQue haria: disenar, programar, probar y mantener aplicaciones "
                   "web, moviles o de escritorio.\n");
            break;
        case 2:
            printf("\nTemas tipicos: programacion, estructuras de datos, bases de "
                   "datos, ingenieria de software.\n");
            break;
        case 3:
            printf("\nPara probarte: crea un juego de adivinar un numero. Fijate si "
                   "disfrutas encontrar y corregir tus propios errores.\n");
            break;
        case 0:
            printf("\nVolviendo al menu principal.\n");
            break;
        default:
            printf("\nOpcion de submenu invalida. Elige 0, 1, 2 o 3.\n");
    }
}

static void linea_redes(int sub)
{
    switch (sub) {
        case 1:
            printf("\nQue haria: disenar, configurar y proteger redes y sistemas "
                   "para que funcionen de forma segura.\n");
            break;
        case 2:
            printf("\nTemas tipicos: redes de computadores, sistemas operativos, "
                   "fundamentos de criptografia y seguridad.\n");
            break;
        case 3:
            printf("\nPara probarte: simula una red pequena (por ejemplo con Cisco "
                   "Packet Tracer) y revisa que tan fuertes son tus contrasenas.\n");
            break;
        case 0:
            printf("\nVolviendo al menu principal.\n");
            break;
        default:
            printf("\nOpcion de submenu invalida. Elige 0, 1, 2 o 3.\n");
    }
}

static void linea_datos(int sub)
{
    switch (sub) {
        case 1:
            printf("\nQue haria: limpiar y analizar datos, y construir modelos que "
                   "ayuden a predecir o a decidir.\n");
            break;
        case 2:
            printf("\nTemas tipicos: estadistica, algebra lineal, Python, bases de "
                   "datos y aprendizaje automatico.\n");
            break;
        case 3:
            printf("\nPara probarte: toma un archivo CSV de datos abiertos y busca "
                   "un patron en una hoja de calculo.\n");
            break;
        case 0:
            printf("\nVolviendo al menu principal.\n");
            break;
        default:
            printf("\nOpcion de submenu invalida. Elige 0, 1, 2 o 3.\n");
    }
}

static void linea_gestion(int sub)
{
    switch (sub) {
        case 1:
            printf("\nQue haria: planear y coordinar proyectos de tecnologia, "
                   "conectando lo que necesita la organizacion con el equipo tecnico.\n");
            break;
        case 2:
            printf("\nTemas tipicos: gestion de proyectos, calidad de software, "
                   "emprendimiento y sistemas de informacion.\n");
            break;
        case 3:
            printf("\nPara probarte: planea en un tablero (tipo Trello) un proyecto "
                   "de tu equipo, con tareas, responsables y fechas.\n");
            break;
        case 0:
            printf("\nVolviendo al menu principal.\n");
            break;
        default:
            printf("\nOpcion de submenu invalida. Elige 0, 1, 2 o 3.\n");
    }
}

static int leer_submenu(const char *nombre_linea)
{
    printf("\n--- %s ---\n", nombre_linea);
    printf("  1) Que haria en esta linea\n");
    printf("  2) Temas que veria\n");
    printf("  3) Una mini-actividad para probar si te gusta\n");
    printf("  0) Volver\n");
    return leer_entero("Elige una opcion: ");
}

/* ===================== Recomendacion y empates =========================== */

/* Marca en sugerida[] las lineas con el puntaje maximo y devuelve cuantas son.
 * Se guardan TODAS las que empatan (no solo la primera) para no inventar un
 * orden que las respuestas no justifican. */
static int calcular_sugeridas(const int pts[], int sugerida[])
{
    int i, max = 0, cuantas = 0;

    for (i = 1; i <= NUM_LINEAS; i++) {
        if (pts[i] > max) {
            max = pts[i];
        }
    }
    for (i = 1; i <= NUM_LINEAS; i++) {
        sugerida[i] = (pts[i] == max);
        if (sugerida[i]) {
            cuantas++;
        }
    }
    return cuantas;
}

static void mostrar_recomendacion(const int pts[], const int sugerida[], int cuantas)
{
    int i, impresas = 0;

    printf("\n===== TU PUNTAJE DE AFINIDAD (maximo 3) =====\n");
    for (i = 1; i <= NUM_LINEAS; i++) {
        printf("  %-24s %d\n", NOMBRES[i], pts[i]);
    }

    /* DECISION SOBRE EL EMPATE: un empate es informacion, no un error. Si el
     * programa eligiera una ganadora por orden de lista, presentaria como
     * "conclusion" una diferencia que no existe. Por eso, ante empate, se
     * nombran todas las lineas empatadas, se dice que la afinidad es parecida y
     * se invita a explorarlas. Nunca se habla de "la correcta". */
    printf("\n===== LINEA PARA EXPLORAR =====\n");
    if (cuantas > 1) {
        if (cuantas == NUM_LINEAS) {
            printf("Tu afinidad esta repartida entre todas las lineas. Es normal en "
                   "primer semestre: explora varias en el menu.\n");
        } else {
            printf("Tus respuestas muestran afinidad parecida con: ");
            for (i = 1; i <= NUM_LINEAS; i++) {
                if (sugerida[i]) {
                    impresas++;
                    printf("%s%s", NOMBRES[i], (impresas < cuantas) ? " y " : "");
                }
            }
            printf(".\nNo hay una sola destacada, y esta bien: explora ambas en el menu.\n");
        }
    } else {
        for (i = 1; i <= NUM_LINEAS; i++) {
            if (sugerida[i]) {
                printf("Una linea para explorar primero: %s.\n", NOMBRES[i]);
            }
        }
    }
    printf("Recuerda: es una sugerencia para explorar, NO un diagnostico. Tus "
           "gustos pueden cambiar a medida que conozcas mas.\n");
}

static void mostrar_menu(const int sugerida[])
{
    int i;

    printf("\n===== MENU DE LINEAS (* = sugerida para explorar) =====\n");
    for (i = 1; i <= NUM_LINEAS; i++) {
        printf("  %d) %s%s\n", i, NOMBRES[i], sugerida[i] ? "  (*)" : "");
    }
    printf("  0) Salir\n");
}

/* ============================== main ===================================== */

int main(void)
{
    double promedio;
    int pts[NUM_LINEAS + 1] = {0};
    int sugerida[NUM_LINEAS + 1] = {0};
    int cuantas, opcion;
    char q1, q2, q3;
    int prefiere_logica;

    printf("==== EXPLORADOR DE LINEA DE PROFUNDIZACION ====\n");
    printf("Responde con sinceridad: no hay respuestas buenas ni malas.\n\n");

    /* --- Promedio --- */
    promedio = leer_promedio();
    mostrar_clasificacion(promedio);

    /* [if simple] El mensaje extra solo tiene sentido en un caso (promedio bajo);
     * en los demas no hay nada distinto que decir, por eso no lleva else. */
    if (promedio < 3.0) {
        printf("Tu promedio es bajo, pero eso NO define tu linea: te conviene "
               "buscar tutorias o apoyo academico.\n");
    }

    /* --- Pregunta 1 --- */
    q1 = pregunta_actividad(pts);

    /* --- Pregunta 2 --- */
    printf("\nPREGUNTA 2 - Disfrutas mas resolver problemas con logica y numeros "
           "que coordinar y comunicarte con otras personas? [S/N]: ");
    q2 = leer_opcion("SN");
    prefiere_logica = (q2 == 'S');

    /* [if-else] Es una pregunta de dos caminos excluyentes y cada uno suma a una
     * linea distinta, asi que if-else expresa exactamente eso. */
    if (prefiere_logica) {
        pts[3]++;   /* logica y numeros: afin a Datos e IA */
    } else {
        pts[4]++;   /* personas y organizacion: afin a Gestion y TI */
    }

    /* --- Pregunta 3 (depende de las respuestas 1 y 2) ---
     * Solo se pregunta cuando Q1 y Q2 dejan a dos lineas "vecinas" compitiendo.
     * Si las respuestas ya apuntan a lineas muy distintas, una tercera pregunta
     * no desempata nada y solo alargaria el cuestionario.
     * [if anidado / if-else anidado, dos niveles de profundidad] */
    q3 = '-';
    if (prefiere_logica) {
        if (q1 == 'A' || q1 == 'C') {
            /* Logica + (programar o datos): compiten Software y Datos. */
            printf("\nPREGUNTA 3 - Cuando resuelves un problema, que te emociona mas?\n");
            printf("  P) Construir la solucion (un programa o aplicacion)\n");
            printf("  D) Analizar datos para descubrir algo nuevo\n");
            printf("Tu respuesta [P/D]: ");
            q3 = leer_opcion("PD");
            /* Dos caminos excluyentes ya validados por leer_opcion: if-else. */
            if (q3 == 'P') {
                pts[1]++;
            } else {
                pts[3]++;
            }
        } else {
            printf("\n(Pregunta 3 omitida: tus respuestas anteriores no la necesitan.)\n");
        }
    } else {
        if (q1 == 'B' || q1 == 'D') {
            /* Personas + (infraestructura u organizacion): compiten Redes y Gestion. */
            printf("\nPREGUNTA 3 - Que te atrae mas?\n");
            printf("  R) Que la infraestructura y los sistemas funcionen y sean seguros\n");
            printf("  G) Liderar el proyecto y coordinar a las personas\n");
            printf("Tu respuesta [R/G]: ");
            q3 = leer_opcion("RG");
            if (q3 == 'R') {
                pts[2]++;
            } else {
                pts[4]++;
            }
        } else {
            printf("\n(Pregunta 3 omitida: tus respuestas anteriores no la necesitan.)\n");
        }
    }

    /* --- Recomendacion (con manejo de empates) --- */
    cuantas = calcular_sugeridas(pts, sugerida);
    mostrar_recomendacion(pts, sugerida, cuantas);

    /* --- Menu principal ---
     * do-while porque el menu debe mostrarse al menos una vez y repetirse hasta
     * que el usuario elija 0.
     * switch porque cada opcion es un numero exacto. Dentro de cada case se
     * llama a la funcion de la linea, que tiene el switch del submenu
     * (switch anidado). El default atrapa cualquier numero fuera de 0-4 y
     * tambien el -1 que devuelve leer_entero ante texto. */
    do {
        mostrar_menu(sugerida);
        opcion = leer_entero("Elige una linea para explorar: ");

        switch (opcion) {
            case 1: linea_desarrollo(leer_submenu(NOMBRES[1])); break;
            case 2: linea_redes(leer_submenu(NOMBRES[2]));      break;
            case 3: linea_datos(leer_submenu(NOMBRES[3]));      break;
            case 4: linea_gestion(leer_submenu(NOMBRES[4]));    break;
            case 0:
                printf("\nGracias por explorar. Recuerda: esto es un punto de "
                       "partida, no una decision definitiva.\n");
                break;
            default:
                printf("\nOpcion invalida. Escribe un numero del 0 al 4.\n");
        }
    } while (opcion != 0);

    return 0;
}
