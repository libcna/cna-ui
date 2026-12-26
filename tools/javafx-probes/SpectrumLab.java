// SPDX-License-Identifier: MIT
// AudioSpectrumListener of a MediaPlayer in JavaFX 21: the defaults of the spectrum properties, how often the listener is
// called, its timestamp and duration, the number of magnitudes and phases, where a sine of 1000 Hz and of 5000 Hz (half the
// amplitude) shows up, the values of quiet bands, and what changes with 64 bands, an interval of 0.05 s and a threshold of -40
// while it plays; then a second player with an interval of 0.05 s set before it plays, at volume 0.5, muted, and paused.

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.media.Media;
import javafx.scene.media.MediaPlayer;
import javafx.stage.Stage;

public class SpectrumLab extends Application {
    static File tone() throws Exception {
        int rate = 44100, seconds = 3;
        ByteBuffer data = ByteBuffer.allocate(rate * seconds * 2).order(ByteOrder.LITTLE_ENDIAN);
        for (int i = 0; i < rate * seconds; i++) {
            double v = 0.5 * Math.sin(2 * Math.PI * 1000 * i / rate) + 0.25 * Math.sin(2 * Math.PI * 5000 * i / rate);
            data.putShort((short) Math.round(v * 32767));
        }
        ByteBuffer head = ByteBuffer.allocate(44).order(ByteOrder.LITTLE_ENDIAN);
        head.put("RIFF".getBytes()).putInt(36 + data.capacity()).put("WAVE".getBytes()).put("fmt ".getBytes()).putInt(16).putShort((short) 1).putShort((short) 1)
                .putInt(rate).putInt(rate * 2).putShort((short) 2).putShort((short) 16).put("data".getBytes()).putInt(data.capacity());
        File file = new File("spectrum-tone.wav");
        try (FileOutputStream out = new FileOutputStream(file)) {
            out.write(head.array());
            out.write(data.array());
        }
        return file;
    }

    int calls = 0;
    long start;

    @Override
    public void start(Stage stage) throws Exception {
        stage.setScene(new Scene(new Pane(), 100, 100));
        stage.show();
        MediaPlayer player = new MediaPlayer(new Media(tone().toURI().toString()));
        System.out.println("defaults bands " + player.getAudioSpectrumNumBands() + " interval " + player.getAudioSpectrumInterval() + " threshold " + player.getAudioSpectrumThreshold()
                + " listener " + player.getAudioSpectrumListener());
        start = System.nanoTime();
        player.setAudioSpectrumListener((timestamp, duration, magnitudes, phases) -> {
            calls++;
            if (calls == 6) {
                player.setAudioSpectrumNumBands(64);
                player.setAudioSpectrumInterval(0.05);
                player.setAudioSpectrumThreshold(-40);
                System.out.println("-- 64 bands, 0.05 s, -40");
            }
            if (calls > 12) {
                if (calls == 13) {
                    player.stop();
                    second();
                }
                return;
            }
            StringBuilder line = new StringBuilder(String.format("call %d at %.3f (wall %.3f) duration %.3f magnitudes %d phases %d", calls, timestamp, (System.nanoTime() - start) / 1e9, duration,
                    magnitudes.length, phases.length));
            float min = 0, max = -1000;
            int top = -1;
            for (int i = 0; i < magnitudes.length; i++) {
                min = Math.min(min, magnitudes[i]);
                if (magnitudes[i] > max) {
                    max = magnitudes[i];
                    top = i;
                }
            }
            line.append(String.format(" min %.2f max %.2f at %d", min, max, top));
            int b5 = (int) Math.round(5000.0 / (22050.0 / magnitudes.length));
            for (int i : new int[] {0, 1, top - 1, top, top + 1, b5 - 1, b5, b5 + 1, magnitudes.length - 1})
                if (i >= 0 && i < magnitudes.length)
                    line.append(String.format(" [%d] %.2f/%.2f", i, magnitudes[i], phases[i]));
            System.out.println(line);
        });
        player.play();
    }

    int seconds = 0;

    void second() {
        try {
            MediaPlayer player = new MediaPlayer(new Media(tone().toURI().toString()));
            player.setAudioSpectrumInterval(0.05);
            player.setVolume(0.5);
            long begin = System.nanoTime();
            player.setAudioSpectrumListener((timestamp, duration, magnitudes, phases) -> {
                seconds++;
                if (seconds == 4)
                    player.setMute(true);
                if (seconds == 7) {
                    player.pause();
                    new Thread(() -> {
                        try {
                            Thread.sleep(500);
                        } catch (InterruptedException e) {
                        }
                        Platform.runLater(() -> {
                            System.out.println("paused for 0.5 s: calls " + seconds + " status " + player.getStatus());
                            player.stop();
                            Platform.exit();
                        });
                    }).start();
                }
                if (seconds <= 8)
                    System.out.println(String.format("second %d at %.3f duration %.3f fx thread %b volume %.1f mute %b status %s [6] %.2f", seconds, timestamp, duration, Platform.isFxApplicationThread(),
                            player.getVolume(), player.isMute(), player.getStatus(), magnitudes[6]));
            });
            player.play();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
}
