#include <jni.h>
#include <string>
#include <algorithm>   // pour std::reverse
#include <climits>     // pour INT_MAX
#include <android/log.h>

// Tag Logcat pour filtrer facilement les messages natifs dans Android Studio.
// Usage : View > Tool Windows > Logcat, puis filtre sur "JNI_DEMO".
#define LOG_TAG "JNI_DEMO"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// -----------------------------------------------------------------------
// Fonction 1 : helloFromJNI
// Retourne une chaîne statique depuis le code natif vers Java.
// Démontre la conversion jstring : NewStringUTF crée un objet Java String
// à partir d'un tableau de caractères UTF-8 côté C++.
// -----------------------------------------------------------------------
extern "C"
JNIEXPORT jstring JNICALL
Java_com_example_jnidemo_MainActivity_helloFromJNI(
        JNIEnv* env,
        jobject /* this */) {

    // Journalisation côté natif : visible dans Logcat sous le tag JNI_DEMO
    LOGI("Appel de helloFromJNI depuis le natif");

    // NewStringUTF alloue un objet Java String géré par le GC Android.
    // La chaîne C sera copiée ; pas besoin de la libérer manuellement.
    return env->NewStringUTF("Bienvenue dans JNI — le pont entre Java et C++ !");
}

// -----------------------------------------------------------------------
// Fonction 2 : factorial
// Calcule le factoriel d'un entier avec gestion d'erreurs explicite.
//
// Codes de retour :
//   >= 0  : résultat valide
//   -1    : entrée négative (n < 0 interdit)
//   -2    : dépassement de capacité d'un int (résultat > INT_MAX)
//
// Remarque : le factoriel de 13 dépasse INT_MAX (2 147 483 647).
// Pour de vraies valeurs grandes, utiliser jlong ou BigInteger côté Java.
// -----------------------------------------------------------------------
extern "C"
JNIEXPORT jint JNICALL
Java_com_example_jnidemo_MainActivity_factorial(
        JNIEnv* /* env */,
        jobject /* this */,
        jint n) {

    // Cas d'erreur 1 : valeur négative non définie mathématiquement
    if (n < 0) {
        LOGI("Erreur factoriel : n negatif (%d)", n);
        return -1;
    }

    // Cas particulier : 0! = 1 par convention mathématique
    if (n == 0) {
        return 1;
    }

    // Calcul itératif avec vérification de dépassement avant chaque multiplication.
    // On compare result avec INT_MAX / i pour éviter l'overflow silencieux.
    long long result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
        // Vérification du dépassement : si le résultat excède la plage d'un int
        if (result > INT_MAX) {
            LOGI("Erreur factoriel : depassement pour n=%d", n);
            return -2;
        }
    }

    LOGI("Factoriel de %d calcule en natif = %lld", n, result);
    return (jint) result;
}

// -----------------------------------------------------------------------
// Fonction 3 : reverseString
// Inverse une chaîne Java transmise depuis le code managé.
//
// Étapes JNI pour manipuler un jstring :
//   1. GetStringUTFChars  : obtenir un pointeur C vers les octets UTF-8
//   2. Traitement C++     : copier dans std::string et inverser
//   3. ReleaseStringUTFChars : libérer la mémoire JNI (obligatoire !)
//   4. NewStringUTF       : créer un nouveau jstring pour le retour
// -----------------------------------------------------------------------
extern "C"
JNIEXPORT jstring JNICALL
Java_com_example_jnidemo_MainActivity_reverseString(
        JNIEnv* env,
        jobject /* this */,
        jstring input) {

    // Vérification : si la référence Java est nulle, retourner une chaîne vide
    if (input == nullptr) {
        return env->NewStringUTF("");
    }

    // GetStringUTFChars : obtenir les octets UTF-8 de la String Java.
    // Le deuxième paramètre (isCopy) indique si JNI a fait une copie.
    // On passe nullptr car on n'a pas besoin de cette information.
    const char* nativeStr = env->GetStringUTFChars(input, nullptr);

    // Si l'allocation échoue (mémoire insuffisante), nativeStr est nullptr
    if (nativeStr == nullptr) {
        return env->NewStringUTF("");
    }

    // Copie dans std::string pour utiliser les algorithmes STL
    std::string str(nativeStr);

    // Libération OBLIGATOIRE du buffer JNI pour éviter les fuites mémoire.
    // À faire dès qu'on n'a plus besoin de nativeStr, avant tout return.
    env->ReleaseStringUTFChars(input, nativeStr);

    // Inversion en place avec l'algorithme std::reverse de la STL
    std::reverse(str.begin(), str.end());

    LOGI("String inversee = %s", str.c_str());

    // Conversion du résultat C++ en objet Java String
    return env->NewStringUTF(str.c_str());
}

// -----------------------------------------------------------------------
// Fonction 4 : sumArray
// Additionne les éléments d'un tableau int[] envoyé depuis Java.
//
// JNI distingue deux modes d'accès aux tableaux primitifs :
//   - GetIntArrayElements : accès direct (peut être une copie ou un pin)
//   - GetPrimitiveArrayCritical : accès bas niveau, plus performant mais
//     restreint les opérations JNI pendant la région critique
//
// Pour ce lab on utilise GetIntArrayElements, plus simple et sûr.
// -----------------------------------------------------------------------
extern "C"
JNIEXPORT jint JNICALL
Java_com_example_jnidemo_MainActivity_sumArray(
        JNIEnv* env,
        jobject /* this */,
        jintArray arr) {

    // Cas d'un tableau null ou vide : retourner 0 sans accès mémoire
    if (arr == nullptr) {
        return 0;
    }

    // Obtenir la longueur du tableau Java
    jsize length = env->GetArrayLength(arr);
    if (length == 0) {
        return 0;
    }

    // Obtenir un pointeur vers les éléments du tableau.
    // JNI peut soit retourner un pointeur direct vers le tas Java
    // soit effectuer une copie selon l'implémentation de la JVM.
    jint* elements = env->GetIntArrayElements(arr, nullptr);

    if (elements == nullptr) {
        return 0;  // Échec d'allocation, on retourne 0 proprement
    }

    // Accumulation de la somme dans un long pour éviter tout débordement
    long long sum = 0;
    for (jsize i = 0; i < length; i++) {
        sum += elements[i];
    }

    // Libération du tableau JNI avec mode 0 (JNI_ABORT possible si on n'a
    // pas modifié le tableau et qu'on veut éviter la copie de retour).
    // Ici mode 0 : libère la mémoire et copie les modifs si nécessaire.
    env->ReleaseIntArrayElements(arr, elements, 0);

    LOGI("Somme du tableau = %lld", sum);

    return (jint) sum;
}