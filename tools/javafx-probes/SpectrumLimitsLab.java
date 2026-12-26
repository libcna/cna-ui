// SPDX-License-Identifier: MIT
// What the spectrum properties of a MediaPlayer of JavaFX 21 keep when they are given values out of their range.

import java.io.File;

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.media.Media;
import javafx.scene.media.MediaPlayer;
import javafx.stage.Stage;

public class SpectrumLimitsLab extends Application {
    @Override
    public void start(Stage stage) throws Exception {
        MediaPlayer player = new MediaPlayer(new Media(SpectrumLab.tone().toURI().toString()));
        for (int bands : new int[] {1, 0, -3, 2, 3, 1000, 100000}) {
            player.setAudioSpectrumNumBands(bands);
            System.out.println("bands " + bands + " -> " + player.getAudioSpectrumNumBands());
        }
        for (double interval : new double[] {0, -1, 0.0001, 0.001, 0.5, 100}) {
            player.setAudioSpectrumInterval(interval);
            System.out.println("interval " + interval + " -> " + player.getAudioSpectrumInterval());
        }
        for (int threshold : new int[] {10, 0, -1, -200, -60}) {
            player.setAudioSpectrumThreshold(threshold);
            System.out.println("threshold " + threshold + " -> " + player.getAudioSpectrumThreshold());
        }
        Platform.exit();
    }
}
