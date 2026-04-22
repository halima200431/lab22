package com.example.lab22;

import android.os.Bundle;
import androidx.appcompat.app.AppCompatActivity;
import android.content.Intent;

public class MainActivity extends AppCompatActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // Redirige vers la nouvelle MainActivity du package jnidemo
        Intent intent = new Intent(this, com.example.jnidemo.MainActivity.class);
        startActivity(intent);
        finish();
    }
}