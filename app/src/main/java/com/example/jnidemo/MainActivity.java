package com.example.jnidemo;

// =====================================================================
// MainActivity — Point d'entrée de l'application JNIDemo
//
// Cette activité illustre quatre appels JNI progressifs :
//   1. Retour d'une String depuis C++
//   2. Calcul d'un factoriel avec gestion d'erreurs par code de retour
//   3. Inversion d'une String transmise au code natif
//   4. Sommation d'un tableau int[] traité côté C++
//
// La bibliothèque partagée libnative-lib.so est chargée statiquement
// au moment du chargement de la classe, avant onCreate().
// =====================================================================

import androidx.appcompat.app.AppCompatActivity;
import android.animation.ObjectAnimator;
import android.os.Bundle;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.TextView;

public class MainActivity extends AppCompatActivity {

    // ------------------------------------------------------------------
    // Déclarations des méthodes natives
    //
    // Le mot-clé "native" indique au compilateur Java que l'implémentation
    // se trouve dans une bibliothèque C/C++ chargée dynamiquement.
    // L'ART (Android Runtime) résoudra ces symboles via dlsym() au premier appel.
    // ------------------------------------------------------------------

    /** Retourne un message de bienvenue construit entièrement en C++. */
    public native String helloFromJNI();

    /**
     * Calcule n! en natif avec codes d'erreur explicites.
     * @param n  entier >= 0
     * @return   n! si valide, -1 si n < 0, -2 si dépassement int
     */
    public native int factorial(int n);

    /**
     * Inverse la chaîne fournie en utilisant std::reverse côté C++.
     * @param s  chaîne source (peut être vide, jamais null de préférence)
     * @return   chaîne inversée
     */
    public native String reverseString(String s);

    /**
     * Additionne les éléments d'un tableau d'entiers en natif.
     * @param values  tableau int[] (peut être vide)
     * @return        somme des éléments, ou 0 si le tableau est vide
     */
    public native int sumArray(int[] values);

    // ------------------------------------------------------------------
    // Chargement de la bibliothèque partagée
    //
    // Ce bloc static s'exécute une seule fois lors du chargement de la classe,
    // avant toute instanciation. "native-lib" correspond au nom déclaré dans
    // CMakeLists.txt (add_library), sans préfixe "lib" ni suffixe ".so".
    //
    // Si la .so est absente ou mal compilée, une UnsatisfiedLinkError est
    // levée ici, stoppant l'application avant même onCreate().
    // ------------------------------------------------------------------
    static {
        System.loadLibrary("native-lib");
    }

    // ------------------------------------------------------------------
    // Cycle de vie Android
    // ------------------------------------------------------------------

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        // Récupération des TextViews déclarés dans activity_main.xml
        TextView tvHello   = findViewById(R.id.tvHello);
        TextView tvFact    = findViewById(R.id.tvFact);
        TextView tvReverse = findViewById(R.id.tvReverse);
        TextView tvArray   = findViewById(R.id.tvArray);

        // Animation d'entrée pour chaque carte (effet fade-in décalé)
        animateCard(tvHello,   0);
        animateCard(tvFact,    120);
        animateCard(tvReverse, 240);
        animateCard(tvArray,   360);

        // --------------------------------------------------------------
        // Appel 1 : message depuis C++
        // --------------------------------------------------------------
        tvHello.setText(helloFromJNI());

        // --------------------------------------------------------------
        // Appel 2 : factoriel de 10
        // On teste le code de retour avant d'afficher le résultat.
        // --------------------------------------------------------------
        int fact10 = factorial(10);
        if (fact10 >= 0) {
            tvFact.setText("10!  =  " + fact10);
        } else if (fact10 == -1) {
            tvFact.setText("Erreur : valeur négative fournie");
        } else {
            tvFact.setText("Erreur : dépassement de capacité int");
        }

        // --------------------------------------------------------------
        // Appel 3 : inversion de chaîne
        // La chaîne traverse la frontière Java→C++ puis revient inversée.
        // --------------------------------------------------------------
        String source   = "JNI is powerful!";
        String reversed = reverseString(source);
        tvReverse.setText("\"" + source + "\"\n→  " + reversed);

        // --------------------------------------------------------------
        // Appel 4 : sommation d'un tableau
        // Le tableau Java est transmis sous forme de jintArray côté C++.
        // --------------------------------------------------------------
        int[] nombres = {10, 20, 30, 40, 50};
        int somme = sumArray(nombres);
        tvArray.setText("{10, 20, 30, 40, 50}  →  Σ = " + somme);
    }

    // ------------------------------------------------------------------
    // Méthode utilitaire : animation de fondu pour les cartes de résultats.
    // Utilise ObjectAnimator pour faire apparaître chaque vue progressivement.
    // ------------------------------------------------------------------
    private void animateCard(View view, long delayMs) {
        view.setAlpha(0f);
        view.setTranslationY(24f);
        ObjectAnimator alphaAnim = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator transAnim = ObjectAnimator.ofFloat(view, "translationY", 24f, 0f);
        alphaAnim.setDuration(400);
        transAnim.setDuration(400);
        alphaAnim.setStartDelay(delayMs);
        transAnim.setStartDelay(delayMs);
        alphaAnim.start();
        transAnim.start();
    }
}