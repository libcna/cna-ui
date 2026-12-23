import javafx.scene.input.*;
public class ProbeKeys { public static void main(String[] a){ for (KeyCode k: KeyCode.values()) System.out.println("CNAUI_KEY_CODE("+k.name()+", 0x"+Integer.toHexString(k.getCode())+")"); } }
