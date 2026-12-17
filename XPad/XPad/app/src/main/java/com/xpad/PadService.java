package com.xpad;

import java.io.BufferedReader;
import java.io.InputStreamReader;

/** Roda no processo do Shizuku, com permissão de shell. */
public class PadService extends IPadService.Stub {
    private Process process;

    @Override public synchronized String start(String bin) {
        stop();
        try {
            process = new ProcessBuilder(bin).redirectErrorStream(true).start();
            String line = new BufferedReader(new InputStreamReader(process.getInputStream())).readLine();
            return line != null ? line : "O processo encerrou sem resposta.";
        } catch (Exception e) {
            return "Erro: " + e.getMessage();
        }
    }

    @Override public synchronized void stop() {
        if (process == null) return;
        process.destroy();
        try { process.waitFor(); } catch (InterruptedException ignored) { }
        process = null;
    }

    @Override public void destroy() {
        stop();
        System.exit(0);
    }
}
