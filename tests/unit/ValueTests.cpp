// SPDX-License-Identifier: MIT
// Texts and results of the value classes (points, colors, gradients, durations, key combinations, converters and
// transforms), compared with what JavaFX 21 prints for the same expressions: tools/javafx-probes/ValueLab.java.
// The lines of its output stand below; a test computes the same line and looks it up by its name.
#include <gtest/gtest.h>

#include <format>
#include <functional>
#include <map>
#include <regex>
#include <set>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/geometry/BoundingBox.hpp"
#include "CNAUI/geometry/Dimension2D.hpp"
#include "CNAUI/geometry/Insets.hpp"
#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/geometry/Pos.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"
#include "CNAUI/geometry/Side.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"
#include "CNAUI/scene/input/InputEvents.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/transform/Transform.hpp"
#include "CNAUI/util/Duration.hpp"
#include "CNAUI/util/converter/BooleanStringConverter.hpp"
#include "CNAUI/util/converter/ByteStringConverter.hpp"
#include "CNAUI/util/converter/CharacterStringConverter.hpp"
#include "CNAUI/util/converter/CurrencyStringConverter.hpp"
#include "CNAUI/util/converter/DefaultStringConverter.hpp"
#include "CNAUI/util/converter/DoubleStringConverter.hpp"
#include "CNAUI/util/converter/FloatStringConverter.hpp"
#include "CNAUI/util/converter/IntegerStringConverter.hpp"
#include "CNAUI/util/converter/LongStringConverter.hpp"
#include "CNAUI/util/converter/NumberStringConverter.hpp"
#include "CNAUI/util/converter/PercentageStringConverter.hpp"
#include "CNAUI/util/converter/ShortStringConverter.hpp"

namespace
{
    const char* const JAVAFX = R"fx(
# geometry
Point2D: Point2D [x = 1.0, y = 2.5]
Point2D ops: 5.0 Point2D [x = 0.6, y = 0.8] 90.0 Point2D [x = 2.0, y = 4.0] 11.0 5.0
Point2D angle 3: 45.00000000000001
Point2D interpolate: Point2D [x = 2.5, y = 5.0]
Insets: Insets [top=1.0, right=2.0, bottom=3.0, left=4.0]
Insets one: Insets [top=5.0, right=5.0, bottom=5.0, left=5.0]
Insets EMPTY: Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]
BoundingBox: BoundingBox [minX:1.0, minY:2.0, minZ:0.0, width:30.0, height:40.0, depth:0.0, maxX:31.0, maxY:42.0, maxZ:0.0]
BoundingBox ops: 31.0 22.0 true false true false true false true
Rectangle2D: Rectangle2D [minX=1.0, minY=2.0, maxX=31.0, maxY=42.0, width=30.0, height=40.0]
Rectangle2D ops: true false true Rectangle2D [minX=0.0, minY=0.0, maxX=0.0, maxY=0.0, width=0.0, height=0.0]
Rectangle2D negative: IllegalArgumentException
Dimension2D: Dimension2D [width = 3.0, height = 4.5]
Pos: BOTTOM_RIGHT RIGHT BASELINE
Side: true true
# Color
toString: 0xff0000ff 0x33669980 0x00000000 0xaabbccff 0x010203ff
web red: 1.0000 0.0000 0.0000 1.0000
web RED: 1.0000 0.0000 0.0000 1.0000
web #f00: 1.0000 0.0000 0.0000 1.0000
web #ff0000: 1.0000 0.0000 0.0000 1.0000
web #ff000080: 1.0000 0.0000 0.0000 0.5020
web 0xff0000: 1.0000 0.0000 0.0000 1.0000
web 0xff000080: 1.0000 0.0000 0.0000 0.5020
web ff0000: 1.0000 0.0000 0.0000 1.0000
web rgb(255,0,0): 1.0000 0.0000 0.0000 1.0000
web rgb(100%,0%,0%): 1.0000 0.0000 0.0000 1.0000
web rgba(255,0,0,0.5): 1.0000 0.0000 0.0000 0.5000
web hsl(120,100%,50%): 0.0000 0.5000 0.0000 1.0000
web hsla(120,100%,50%,0.3): 0.0000 0.5000 0.0000 0.3000
web transparent: 0.0000 0.0000 0.0000 0.0000
web #12: IllegalArgumentException
web nothing: IllegalArgumentException
web : IllegalArgumentException
web  red : IllegalArgumentException
web rgb(300,0,0): 1.0000 0.0000 0.0000 1.0000
web hsl(480, 50%, 25%): 0.1250 0.2500 0.1250 1.0000
web lightgoldenrodyellow: 0.9804 0.9804 0.8235 1.0000
web grey: 0.5020 0.5020 0.5020 1.0000
web #FFF8: 1.0000 1.0000 1.0000 0.5333
web with opacity: 0.2000 0.4000 0.6000 0.2500 | 1.0000 0.0000 0.0000 0.2500
valueOf null: NullPointerException
hsb: 0.4000 0.6000 0.8000 1.0000 | 1.0000 0.0000 0.5000 1.0000 | 0.5000 0.2500 0.0000 0.5000
components: 210.0000 0.6667 0.6000
grey components: 0.0000 0.0000 0.5020
brighter: 0.2857 0.5714 0.8571 1.0000 | 0.0714 0.0714 0.0714 1.0000 | 1.0000 1.0000 1.0000 1.0000
darker: 0.1400 0.2800 0.4200 1.0000 | 0.7000 0.7000 0.7000 1.0000
saturate: 0.0286 0.3143 0.6000 1.0000 | 0.5020 0.5020 0.5020 1.0000
desaturate: 0.3200 0.4600 0.6000 1.0000
grayscale: 0.3680 0.3680 0.3680 1.0000
invert: 0.8000 0.6000 0.4000 1.0000
deriveColor: 0.4800 0.4800 0.7200 0.5000 | 0.1000 0.1000 0.1000 1.0000
interpolate: 0.7500 0.0000 0.2500 1.0000 | 1.0000 0.0000 0.0000 1.0000 | 0.0000 0.0000 1.0000 1.0000
gray: 0.3000 0.3000 0.3000 1.0000 | 0.5020 0.5020 0.5020 0.5000
isOpaque: true false
out of range: IllegalArgumentException IllegalArgumentException IllegalArgumentException
equals: true false
# Paint
Stop: 0xff0000ff 50.0%
LinearGradient: linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
LinearGradient reflect: linear-gradient(from 0.0px 0.0px to 10.0px 20.0px, reflect, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 80.0%, 0x0000ffff 100.0%)
RadialGradient: radial-gradient(focus-angle 45.0deg, focus-distance 30.0% , center 50.0% 50.0%, radius 70.0%, repeat, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
valueOf linear-gradient(to right, red, blue): linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
valueOf linear-gradient(to bottom right, red 20%, blue 80%): linear-gradient(from 0.0% 0.0% to 100.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 80.0%, 0x0000ffff 100.0%)
valueOf linear-gradient(from 0px 0px to 10px 20px, reflect, red, green 30%, blue): linear-gradient(from 0.0px 0.0px to 10.0px 20.0px, reflect, 0xff0000ff 0.0%, 0x008000ff 30.0%, 0x0000ffff 100.0%)
valueOf radial-gradient(radius 50%, red, blue): radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 0.0% 0.0%, radius 50.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
valueOf radial-gradient(focus-angle 45deg, focus-distance 30%, center 50% 50%, radius 70%, repeat, red, blue): radial-gradient(focus-angle 45.0deg, focus-distance 30.0% , center 50.0% 50.0%, radius 70.0%, repeat, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
valueOf linear-gradient(red, blue): linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
valueOf red: 0xff0000ff
valueOf #00ff0080: 0x00ff0080
gradient stops normalised: [0xff0000ff 0.0%, 0xff0000ff 30.0%, 0x0000ffff 60.0%, 0x0000ffff 100.0%]
gradient no stops: [0x00000000 0.0%, 0x00000000 100.0%]
gradient unordered: [0x0000ffff 0.0%, 0x0000ffff 20.0%, 0x008000ff 20.0%, 0xff0000ff 80.0%, 0xff0000ff 100.0%]
# Duration
toString: 1500.0 ms | 2000.0 ms | 0.0 ms | INDEFINITE | UNKNOWN | 90000.0 ms | 3600000.0 ms
valueOf 1.5s: 1500.0 ms
valueOf 250ms: 250.0 ms
valueOf 2m: 120000.0 ms
valueOf 1h: 3600000.0 ms
valueOf 10: IllegalArgumentException
valueOf s: NumberFormatException
valueOf 1.5 s: IllegalArgumentException
valueOf -3s: -3000.0 ms
valueOf 1e3ms: IllegalArgumentException
valueOf 0.5h: 1800000.0 ms
valueOf indefinite: NumberFormatException
valueOf : IllegalArgumentException
conversions: 90000.0 90.0 1.5 0.025
arithmetic: 90500.0 ms | -30000.0 ms | 180000.0 ms | 22500.0 ms | -90000.0 ms | 3.0 ms
compare: true true 1 true true true true false false
indefinite arithmetic: INDEFINITE | UNKNOWN | UNKNOWN | UNKNOWN | -Infinity ms | UNKNOWN
# KeyCombination
valueOf Ctrl+S: KeyCodeCombination name 'Ctrl+S' display 'Ctrl+S' toString 'Ctrl+S'
valueOf ctrl+s: KeyCodeCombination name 'Ctrl+S' display 'Ctrl+S' toString 'Ctrl+S'
valueOf Shortcut+Shift+Z: KeyCodeCombination name 'Shift+Shortcut+Z' display 'Ctrl+Shift+Z' toString 'Shift+Shortcut+Z'
valueOf Alt+F4: KeyCodeCombination name 'Alt+F4' display 'Alt+F4' toString 'Alt+F4'
valueOf Ctrl+Alt+Delete: KeyCodeCombination name 'Ctrl+Alt+Delete' display 'Ctrl+Alt+Delete' toString 'Ctrl+Alt+Delete'
valueOf Shift+Ctrl+A: KeyCodeCombination name 'Shift+Ctrl+A' display 'Ctrl+Shift+A' toString 'Shift+Ctrl+A'
valueOf Meta+Q: KeyCodeCombination name 'Meta+Q' display 'Meta+Q' toString 'Meta+Q'
valueOf F5: KeyCodeCombination name 'F5' display 'F5' toString 'F5'
valueOf Ctrl+'+': KeyCharacterCombination name 'Ctrl+'+'' display 'Ctrl++' toString 'Ctrl+'+''
valueOf Ctrl+Plus: KeyCodeCombination name 'Ctrl+Plus' display 'Ctrl++' toString 'Ctrl+Plus'
valueOf Ctrl+Add: KeyCodeCombination name 'Ctrl+Add' display 'Ctrl++' toString 'Ctrl+Add'
valueOf Shift+Tab: KeyCodeCombination name 'Shift+Tab' display 'Shift+Tab' toString 'Shift+Tab'
valueOf Ctrl+Page Up: KeyCodeCombination name 'Ctrl+Page Up' display 'Ctrl+Page Up' toString 'Ctrl+Page Up'
valueOf Ctrl+PAGE_UP: KeyCharacterCombination name 'Ctrl+'PAGE_UP'' display 'Ctrl+PAGE_UP' toString 'Ctrl+'PAGE_UP''
valueOf Ctrl+Digit1: KeyCharacterCombination name 'Ctrl+'Digit1'' display 'Ctrl+Digit1' toString 'Ctrl+'Digit1''
valueOf Ctrl+1: KeyCodeCombination name 'Ctrl+1' display 'Ctrl+1' toString 'Ctrl+1'
valueOf Ctrl+Space: KeyCodeCombination name 'Ctrl+Space' display 'Ctrl+Space' toString 'Ctrl+Space'
valueOf Ignore Shift+Ctrl+A: KeyCodeCombination name 'Ignore Shift+Ctrl+A' display 'Ctrl+A' toString 'Ignore Shift+Ctrl+A'
valueOf Ctrl+Ctrl+A: IllegalArgumentException
valueOf Ctrl+: IllegalArgumentException
valueOf Ctrl+NoSuchKey: KeyCharacterCombination name 'Ctrl+'NoSuchKey'' display 'Ctrl+NoSuchKey' toString 'Ctrl+'NoSuchKey''
valueOf Ctrl+A+B: IllegalArgumentException
valueOf : StringIndexOutOfBoundsException
valueOf Ctrl+Enter: KeyCodeCombination name 'Ctrl+Enter' display 'Ctrl+↵' toString 'Ctrl+Enter'
valueOf Alt+Left: KeyCodeCombination name 'Alt+Left' display 'Alt+←' toString 'Alt+Left'
valueOf Ctrl+Comma: KeyCodeCombination name 'Ctrl+Comma' display 'Ctrl+,' toString 'Ctrl+Comma'
valueOf Ctrl+,: KeyCharacterCombination name 'Ctrl+','' display 'Ctrl+,' toString 'Ctrl+',''
valueOf Ctrl+Numpad 5: KeyCodeCombination name 'Ctrl+Numpad 5' display 'Ctrl+Numpad5' toString 'Ctrl+Numpad 5'
valueOf Ctrl+ß: KeyCharacterCombination name 'Ctrl+'ß'' display 'Ctrl+ß' toString 'Ctrl+'ß''
code combination: Ignore Shift+Ctrl+S | Ctrl+S | ANY DOWN UP UP UP
match: true true false false
character combination: Ctrl+'+' | Ctrl++ | +
equals: true true true
no key: ||
modifier: Ctrl | Ignore Shift | Shortcut | CONTROL DOWN
duplicate modifier: IllegalArgumentException
modifier key as main: IllegalArgumentException IllegalArgumentException
KeyCode: A='A'/65L DIGIT1='1'/49D NUMPAD5='Numpad 5'/101DK ENTER='Enter'/10W ESCAPE='Esc'/27 SPACE='Space'/32W PAGE_UP='Page Up'/33N BACK_SPACE='Backspace'/8 DELETE='Delete'/127 F12='F12'/123F LEFT='Left'/37AN KP_LEFT='Numpad Left'/226ANK COMMA='Comma'/44 PLUS='Plus'/521 ADD='Add'/107 SUBTRACT='Subtract'/109 MINUS='Minus'/45 EQUALS='Equals'/61 SLASH='Slash'/47 BACK_SLASH='Back Slash'/92 OPEN_BRACKET='Open Bracket'/91 QUOTE='Quote'/222 BACK_QUOTE='Back Quote'/192 SEMICOLON='Semicolon'/59 PERIOD='Period'/46 CAPS='Caps Lock'/20 SHIFT='Shift'/16M CONTROL='Ctrl'/17M ALT='Alt'/18M META='Meta'/157M WINDOWS='Windows'/524M CONTEXT_MENU='Context Menu'/525 TAB='Tab'/9W HOME='Home'/36N INSERT='Insert'/155 PRINTSCREEN='Print Screen'/154 NUM_LOCK='Num Lock'/144 UNDEFINED='Undefined'/0 MULTIPLY='Multiply'/106 DECIMAL='Decimal'/110 ALT_GRAPH='Alt Graph'/65406M PAUSE='Pause'/19 
getKeyCode: ENTER PAGE_UP null A null
# converters
Integer: 42 | 17 | null | NumberFormatException | NumberFormatException | |
Double: 1.5 | 100.0 | 1.0E10 | 0.3333333333333333 | 2.5 | 1000.0 | NumberFormatException | 1.0E-5 | NaN | 1234567.125
Float: 1.5 | 0.1 | 2.25
Long: 123456789012 | -5
Short Byte: 7 | 12 | NumberFormatException
Boolean: true | true | false | true | null | |
Character: x | a | null|
Default: a b |  a ||
Number: 1,234,567.891 | 0.5 | 42 | -1,234.568 | 1234.5 | 12 | null | RuntimeException | 0 | 123,456,789,012,345 | |
Number pattern: 1,234.50 | 0.13 | -3.00 | 1234.5 | 1.235 | 007 | 2 | 25.6% | 1.23E4
Number German: 1.234.567,891 | 1234.5
Percentage: 26% | 100% | 0% | 0.25 | RuntimeException | 1,250%
Currency: $1,234.50 | -$3.00 | $0.13 | 1234.5 | RuntimeException
LocalDate: 3/9/2024 | 2024-03-09 | DateTimeParseException | null | Mar 9, 2024 | March 9, 2024 | Saturday, March 9, 2024 | 2099-12-31 | 2005-01-02
LocalTime: 2:05~PM | DateTimeParseException | DateTimeParseException | 2:05~PM | 12:00~AM | 12:30~AM
LocalDateTime: 3/9/2024, 2:05~PM | DateTimeParseException | Mar 9, 2024, 2:05~PM
# transforms
Translate: Translate [x=1.0, y=2.0, z=0.0]
Scale: Scale [x=2.0, y=3.0, z=1.0, pivotX=10.0, pivotY=20.0, pivotZ=0.0]
Rotate: Rotate [angle=30.0, pivotX=5.0, pivotY=6.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]]
Shear: Shear [x=0.5, y=0.25, pivotX=0.0, pivotY=0.0]
Affine: Affine [
	0.0, -1.0, 0.0, 10.0
	1.0, -0.0, 0.0, -5.0
	0.0, 0.0, 1.0, 0.0
]
Affine elements: 0.000 -1.000 10.000 1.000 -0.000 -5.000
transform point: Point2D [x = 10.0, y = 10.0] | Point2D [x = 12.0, y = 26.0] | Point2D [x = 5.0, y = 5.0] | NonInvertibleTransformException | Point2D [x = 6.123233995736766E-17, y = 1.0] | Point2D [x = 1.0, y = 2.0]
concatenation: Point2D [x = 12.0, y = 2.0] | Point2D [x = 22.0, y = 2.0] | Rotate [angle=-45.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | false true true 1.0 6.0
bounds: BoundingBox [minX:-20.0, minY:0.0, minZ:0.0, width:20.0, height:10.000000000000002, depth:0.0, maxX:0.0, maxY:10.000000000000002, maxZ:0.0] | BoundingBox [minX:-5.0, minY:-5.0, minZ:0.0, width:20.0, height:40.0, depth:0.0, maxX:15.0, maxY:35.0, maxZ:0.0]
similarTo: true false
)fx";

    /// The output of tools/javafx-probes/ValueLab2.java, which asks for more of the same.
    const char* const JAVAFX2 = R"fx(
# keys
valueOf Ctrl+Alt+Shift+Meta+X: name 'Shift+Ctrl+Alt+Meta+X' display 'Ctrl+Alt+Shift+Meta+X' KeyCode DDDDU
valueOf Meta+Shift+Alt+Ctrl+X: name 'Shift+Ctrl+Alt+Meta+X' display 'Ctrl+Alt+Shift+Meta+X' KeyCode DDDDU
valueOf Shortcut+Alt+Shift+X: name 'Shift+Alt+Shortcut+X' display 'Ctrl+Alt+Shift+X' KeyCode DUDUD
valueOf Shortcut+Ctrl+X: name 'Ctrl+Shortcut+X' display 'Ctrl+X' KeyCode UDUUD
valueOf Ctrl+enter: name 'Ctrl+Enter' display 'Ctrl+↵' KeyCode UDUUU
valueOf Ctrl+ENTER: name 'Ctrl+Enter' display 'Ctrl+↵' KeyCode UDUUU
valueOf Ctrl+page up: name 'Ctrl+Page Up' display 'Ctrl+Page Up' KeyCode UDUUU
valueOf Ctrl+Esc: name 'Ctrl+Esc' display 'Ctrl+Escape' KeyCode UDUUU
valueOf Ctrl+Escape: name 'Ctrl+'Escape'' display 'Ctrl+Escape' KeyCharacter UDUUU
valueOf ctrl+SHIFT+a: name 'Shift+Ctrl+A' display 'Ctrl+Shift+A' KeyCode DDUUU
valueOf CTRL+A: name 'Ctrl+A' display 'Ctrl+A' KeyCode UDUUU
valueOf Control+A: IllegalArgumentException
valueOf Ignore Ctrl+Ignore Alt+A: name 'Ignore Ctrl+Ignore Alt+A' display 'A' KeyCode UAAUU
valueOf Ignore Shortcut+A: name 'Ignore Shortcut+A' display 'A' KeyCode UUUUA
valueOf Shift+'A': name 'Shift+'A'' display 'Shift+A' KeyCharacter DUUUU
valueOf Ctrl+'a': name 'Ctrl+'a'' display 'Ctrl+a' KeyCharacter UDUUU
valueOf 'x': name ''x'' display 'x' KeyCharacter UUUUU
valueOf x: name 'X' display 'X' KeyCode UUUUU
valueOf X: name 'X' display 'X' KeyCode UUUUU
valueOf Ctrl + S: name 'Ctrl+S' display 'Ctrl+S' KeyCode UDUUU
valueOf  Ctrl+S : name 'Ctrl+S' display 'Ctrl+S' KeyCode UDUUU
valueOf Ctrl+S : name 'Ctrl+S' display 'Ctrl+S' KeyCode UDUUU
valueOf Ctrl+Shift: IllegalArgumentException
valueOf Shift: IllegalArgumentException
valueOf Ctrl+': IllegalArgumentException
valueOf Ctrl+'': name 'Ctrl+'\'\''' display 'Ctrl+''' KeyCharacter UDUUU
valueOf Ctrl+'ab': name 'Ctrl+'ab'' display 'Ctrl+ab' KeyCharacter UDUUU
valueOf Alt+Shortcut+Ignore Shift+F1: name 'Ignore Shift+Alt+Shortcut+F1' display 'Ctrl+Alt+F1' KeyCode AUDUD
valueOf Ctrl+Undefined: IllegalArgumentException
valueOf Ctrl+Windows: name 'Ctrl+Windows' display 'Ctrl+Windows' KeyCode UDUUU
valueOf Ctrl+Backspace: name 'Ctrl+Backspace' display 'Ctrl+Back Space' KeyCode UDUUU
valueOf Ctrl+Back Space: name 'Ctrl+'Back Space'' display 'Ctrl+Back Space' KeyCharacter UDUUU
valueOf Ctrl+Caps Lock: name 'Ctrl+Caps Lock' display 'Ctrl+Caps' KeyCode UDUUU
valueOf Ctrl+Numpad Left: name 'Ctrl+Numpad Left' display 'Ctrl+Kp Left' KeyCode UDUUU
valueOf Ctrl+Minus: name 'Ctrl+Minus' display 'Ctrl+-' KeyCode UDUUU
valueOf Ctrl+-: name 'Ctrl+'-'' display 'Ctrl+-' KeyCharacter UDUUU
valueOf Ctrl+Equals: name 'Ctrl+Equals' display 'Ctrl+=' KeyCode UDUUU
valueOf Ctrl+=: name 'Ctrl+'='' display 'Ctrl+=' KeyCharacter UDUUU
valueOf Ctrl+Slash: name 'Ctrl+Slash' display 'Ctrl+/' KeyCode UDUUU
valueOf Ctrl+/: name 'Ctrl+'/'' display 'Ctrl+/' KeyCharacter UDUUU
valueOf Ctrl+Period: name 'Ctrl+Period' display 'Ctrl+.' KeyCode UDUUU
valueOf Ctrl+.: name 'Ctrl+'.'' display 'Ctrl+.' KeyCharacter UDUUU
valueOf Ctrl+A,B: name 'Ctrl+'A,B'' display 'Ctrl+A,B' KeyCharacter UDUUU
valueOf Ctrl+Ampersand: name 'Ctrl+Ampersand' display 'Ctrl+&' KeyCode UDUUU
valueOf Ctrl+0: name 'Ctrl+0' display 'Ctrl+0' KeyCode UDUUU
valueOf Ctrl+Numpad 0: name 'Ctrl+Numpad 0' display 'Ctrl+Numpad0' KeyCode UDUUU
shortcut code: name 'Shortcut+S' display 'Ctrl+S' KeyCode UUUUD | name 'Ignore Shortcut+S' display 'S' KeyCode UUUUA | name 'Ctrl+Shortcut+S' display 'Ctrl+S' KeyCode UDUUD | name 'Shift+Ignore Alt+S' display 'Shift+S' KeyCode DUAUU
shortcut match: true false false true false
shortcut with ctrl any: name 'Ignore Ctrl+Shortcut+S' display 'Ctrl+S' KeyCode UAUUD
character errors: Ctrl+'' NullPointerException
equals: false true false false
display text unlike the name: ENTER=↵ BACK_SPACE=Back Space SHIFT=IllegalArgumentException CONTROL=IllegalArgumentException ALT=IllegalArgumentException CAPS=Caps ESCAPE=Escape LEFT=← UP=↑ RIGHT=→ DOWN=↓ COMMA=, MINUS=- PERIOD=. SLASH=/ SEMICOLON=; EQUALS== OPEN_BRACKET=[ BACK_SLASH=\ CLOSE_BRACKET=] NUMPAD0=Numpad0 NUMPAD1=Numpad1 NUMPAD2=Numpad2 NUMPAD3=Numpad3 NUMPAD4=Numpad4 NUMPAD5=Numpad5 NUMPAD6=Numpad6 NUMPAD7=Numpad7 NUMPAD8=Numpad8 NUMPAD9=Numpad9 MULTIPLY=* ADD=+ SUBTRACT=- DECIMAL=. DIVIDE=/ PRINTSCREEN=Printscreen META=IllegalArgumentException BACK_QUOTE=` QUOTE=" KP_UP=Kp Up KP_DOWN=Kp Down KP_LEFT=Kp Left KP_RIGHT=Kp Right AMPERSAND=& ASTERISK=* QUOTEDBL=Quotedbl LESS=< GREATER=> BRACELEFT={ BRACERIGHT=} AT=@ COLON=: CIRCUMFLEX=^ DOLLAR=$ EURO_SIGN=€ EXCLAMATION_MARK=! LEFT_PARENTHESIS=( NUMBER_SIGN=# PLUS=+ RIGHT_PARENTHESIS=) UNDERSCORE=_ MODECHANGE=Modechange INPUT_METHOD_ON_OFF=Input Method On Off PROPS=Props UNDEFINED=IllegalArgumentException EJECT_TOGGLE=Eject Toggle FAST_FWD=Fast Fwd TRACK_PREV=Track Prev TRACK_NEXT=Track Next SHORTCUT=IllegalArgumentException 
names: ENTER=Enter;BACK_SPACE=Backspace;TAB=Tab;CANCEL=Cancel;CLEAR=Clear;SHIFT=Shift;CONTROL=Ctrl;ALT=Alt;PAUSE=Pause;CAPS=Caps Lock;ESCAPE=Esc;SPACE=Space;PAGE_UP=Page Up;PAGE_DOWN=Page Down;END=End;HOME=Home;LEFT=Left;UP=Up;RIGHT=Right;DOWN=Down;COMMA=Comma;MINUS=Minus;PERIOD=Period;SLASH=Slash;DIGIT0=0;DIGIT1=1;DIGIT2=2;DIGIT3=3;DIGIT4=4;DIGIT5=5;DIGIT6=6;DIGIT7=7;DIGIT8=8;DIGIT9=9;SEMICOLON=Semicolon;EQUALS=Equals;A=A;B=B;C=C;D=D;E=E;F=F;G=G;H=H;I=I;J=J;K=K;L=L;M=M;N=N;O=O;P=P;Q=Q;R=R;S=S;T=T;U=U;V=V;W=W;X=X;Y=Y;Z=Z;OPEN_BRACKET=Open Bracket;BACK_SLASH=Back Slash;CLOSE_BRACKET=Close Bracket;NUMPAD0=Numpad 0;NUMPAD1=Numpad 1;NUMPAD2=Numpad 2;NUMPAD3=Numpad 3;NUMPAD4=Numpad 4;NUMPAD5=Numpad 5;NUMPAD6=Numpad 6;NUMPAD7=Numpad 7;NUMPAD8=Numpad 8;NUMPAD9=Numpad 9;MULTIPLY=Multiply;ADD=Add;SEPARATOR=Separator;SUBTRACT=Subtract;DECIMAL=Decimal;DIVIDE=Divide;DELETE=Delete;NUM_LOCK=Num Lock;SCROLL_LOCK=Scroll Lock;F1=F1;F2=F2;F3=F3;F4=F4;F5=F5;F6=F6;F7=F7;F8=F8;F9=F9;F10=F10;F11=F11;F12=F12;F13=F13;F14=F14;F15=F15;F16=F16;F17=F17;F18=F18;F19=F19;F20=F20;F21=F21;F22=F22;F23=F23;F24=F24;PRINTSCREEN=Print Screen;INSERT=Insert;HELP=Help;META=Meta;BACK_QUOTE=Back Quote;QUOTE=Quote;KP_UP=Numpad Up;KP_DOWN=Numpad Down;KP_LEFT=Numpad Left;KP_RIGHT=Numpad Right;DEAD_GRAVE=Dead Grave;DEAD_ACUTE=Dead Acute;DEAD_CIRCUMFLEX=Dead Circumflex;DEAD_TILDE=Dead Tilde;DEAD_MACRON=Dead Macron;DEAD_BREVE=Dead Breve;DEAD_ABOVEDOT=Dead Abovedot;DEAD_DIAERESIS=Dead Diaeresis;DEAD_ABOVERING=Dead Abovering;DEAD_DOUBLEACUTE=Dead Doubleacute;DEAD_CARON=Dead Caron;DEAD_CEDILLA=Dead Cedilla;DEAD_OGONEK=Dead Ogonek;DEAD_IOTA=Dead Iota;DEAD_VOICED_SOUND=Dead Voiced Sound;DEAD_SEMIVOICED_SOUND=Dead Semivoiced Sound;AMPERSAND=Ampersand;ASTERISK=Asterisk;QUOTEDBL=Double Quote;LESS=Less;GREATER=Greater;BRACELEFT=Left Brace;BRACERIGHT=Right Brace;AT=At;COLON=Colon;CIRCUMFLEX=Circumflex;DOLLAR=Dollar;EURO_SIGN=Euro Sign;EXCLAMATION_MARK=Exclamation Mark;INVERTED_EXCLAMATION_MARK=Inverted Exclamation Mark;LEFT_PARENTHESIS=Left Parenthesis;NUMBER_SIGN=Number Sign;PLUS=Plus;RIGHT_PARENTHESIS=Right Parenthesis;UNDERSCORE=Underscore;WINDOWS=Windows;CONTEXT_MENU=Context Menu;FINAL=Final;CONVERT=Convert;NONCONVERT=Nonconvert;ACCEPT=Accept;MODECHANGE=Mode Change;KANA=Kana;KANJI=Kanji;ALPHANUMERIC=Alphanumeric;KATAKANA=Katakana;HIRAGANA=Hiragana;FULL_WIDTH=Full Width;HALF_WIDTH=Half Width;ROMAN_CHARACTERS=Roman Characters;ALL_CANDIDATES=All Candidates;PREVIOUS_CANDIDATE=Previous Candidate;CODE_INPUT=Code Input;JAPANESE_KATAKANA=Japanese Katakana;JAPANESE_HIRAGANA=Japanese Hiragana;JAPANESE_ROMAN=Japanese Roman;KANA_LOCK=Kana Lock;INPUT_METHOD_ON_OFF=Input Method On/Off;CUT=Cut;COPY=Copy;PASTE=Paste;UNDO=Undo;AGAIN=Again;FIND=Find;PROPS=Properties;STOP=Stop;COMPOSE=Compose;ALT_GRAPH=Alt Graph;BEGIN=Begin;UNDEFINED=Undefined;SOFTKEY_0=Softkey 0;SOFTKEY_1=Softkey 1;SOFTKEY_2=Softkey 2;SOFTKEY_3=Softkey 3;SOFTKEY_4=Softkey 4;SOFTKEY_5=Softkey 5;SOFTKEY_6=Softkey 6;SOFTKEY_7=Softkey 7;SOFTKEY_8=Softkey 8;SOFTKEY_9=Softkey 9;GAME_A=Game A;GAME_B=Game B;GAME_C=Game C;GAME_D=Game D;STAR=Star;POUND=Pound;POWER=Power;INFO=Info;COLORED_KEY_0=Colored Key 0;COLORED_KEY_1=Colored Key 1;COLORED_KEY_2=Colored Key 2;COLORED_KEY_3=Colored Key 3;EJECT_TOGGLE=Eject;PLAY=Play;RECORD=Record;FAST_FWD=Fast Forward;REWIND=Rewind;TRACK_PREV=Previous Track;TRACK_NEXT=Next Track;CHANNEL_UP=Channel Up;CHANNEL_DOWN=Channel Down;VOLUME_UP=Volume Up;VOLUME_DOWN=Volume Down;MUTE=Mute;COMMAND=Command;SHORTCUT=Shortcut;
# transforms
inverse of Translate [x=3.0, y=4.0, z=0.0]: Translate [x=-3.0, y=-4.0, z=0.0]
inverse of Scale [x=2.0, y=4.0, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0]: Scale [x=0.5, y=0.25, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0]
inverse of Scale [x=2.0, y=4.0, z=1.0, pivotX=10.0, pivotY=20.0, pivotZ=0.0]: Scale [x=0.5, y=0.25, z=1.0, pivotX=10.0, pivotY=20.0, pivotZ=0.0]
inverse of Rotate [angle=30.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]]: Rotate [angle=-30.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]]
inverse of Rotate [angle=30.0, pivotX=5.0, pivotY=6.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]]: Rotate [angle=-30.0, pivotX=5.0, pivotY=6.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]]
inverse of Shear [x=0.5, y=0.25, pivotX=0.0, pivotY=0.0]: Affine [
	1.1428571428571428, -0.5714285714285714, 0.0, 0.0
	-0.2857142857142857, 1.1428571428571428, 0.0, 0.0
	0.0, 0.0, 1.0, 0.0
]
inverse of Shear [x=0.5, y=0.25, pivotX=1.0, pivotY=2.0]: Affine [
	1.1428571428571428, -0.5714285714285714, 0.0, 1.0
	-0.2857142857142857, 1.1428571428571428, 0.0, 0.0
	0.0, 0.0, 1.0, 0.0
]
inverse of Affine [
	1.0, 2.0, 0.0, 3.0
	4.0, 5.0, 0.0, 6.0
	0.0, 0.0, 1.0, 0.0
]: Affine [
	-1.6666666666666667, 0.6666666666666666, 0.0, 1.0
	1.3333333333333333, -0.3333333333333333, 0.0, -2.0
	0.0, 0.0, 1.0, 0.0
]
inverse of Scale [x=0.0, y=1.0, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0]: NonInvertibleTransformException
concat: Translate [x=4.0, y=6.0, z=0.0] | Scale [x=6.0, y=6.0, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0] | Rotate [angle=30.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Scale [x=2.0, y=2.0, z=1.0, pivotX=-1.0, pivotY=-2.0, pivotZ=0.0] | Rotate [angle=30.0, pivotX=1.0, pivotY=1.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Scale [x=6.0, y=6.0, z=1.0, pivotX=1.0, pivotY=1.0, pivotZ=0.0] | Scale [x=2.0, y=2.0, z=1.0, pivotX=-2.0, pivotY=-2.0, pivotZ=0.0]
clone: Rotate [angle=30.0, pivotX=5.0, pivotY=6.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Affine [
	1.0, 2.0, 0.0, 3.0
	4.0, 5.0, 0.0, 6.0
	0.0, 0.0, 1.0, 0.0
]
rotate 90 matrix: 6.123233995736766E-17 -1.0 -1.0 -1.2246467991473532E-16 -1.0 0.7071067811865476 2.4492935982947064E-16 6.123233995736766E-17
affine rotation: 0.0 -1.0 1.0 -0.0 | -1.0 0.0 0.0 -1.0 | -0.0 -1.0 | 0.7071067811865476
Transform factories: Translate [x=1.0, y=2.0, z=0.0] | Rotate [angle=30.0, pivotX=1.0, pivotY=2.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Scale [x=2.0, y=3.0, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0] | Shear [x=1.0, y=2.0, pivotX=0.0, pivotY=0.0] | Affine [
	1.0, 3.0, 0.0, 5.0
	2.0, 4.0, 0.0, 6.0
	0.0, 0.0, 1.0, 0.0
]
# other
Duration valueOf: NumberFormatException | 500.0 ms | 5000.0 ms | IllegalArgumentException | IllegalArgumentException | NumberFormatException | IllegalArgumentException | NumberFormatException | NumberFormatException | IllegalArgumentException | IllegalArgumentException | IllegalArgumentException
Duration toString: 0.5 ms | 1.0E10 ms | 0.3333333333333333 ms | 0.0 ms | 12.25 ms
web hsl(0,100%,50%): 0.5000 0.0000 0.0000 1.0000
web hsl(240,100%,100%): 0.0000 0.0000 1.0000 1.0000
web hsl(60,0%,50%): 0.5000 0.5000 0.5000 1.0000
web hsla(300,50%,50%,1): 0.5000 0.2500 0.5000 1.0000
web hsb(120,100%,50%): IllegalArgumentException
web hsba(120,100%,50%,0.5): IllegalArgumentException
web rgb(10,20,30): 0.0392 0.0784 0.1176 1.0000
web rgb(10.5,20,30): IllegalArgumentException
web rgb(10%, 20%, 30%): 0.1000 0.2000 0.3000 1.0000
web rgba(10,20,30,50%): IllegalArgumentException
web rgb(-5,0,0): 0.0000 0.0000 0.0000 1.0000
web rgba(0,0,0,2): 0.0000 0.0000 0.0000 1.0000
web #FF0000: 1.0000 0.0000 0.0000 1.0000
web #Ff0: 1.0000 1.0000 0.0000 1.0000
web 0XFF0000: 1.0000 0.0000 0.0000 1.0000
web Red: 1.0000 0.0000 0.0000 1.0000
web rED: 1.0000 0.0000 0.0000 1.0000
web rgb(1,2): IllegalArgumentException
web rgb(1,2,3,4): IllegalArgumentException
web rgba(1,2,3): IllegalArgumentException
web hsl(120deg,100%,50%): IllegalArgumentException
web RGB(255,0,0): 1.0000 0.0000 0.0000 1.0000
web rgb( 255 , 0 , 0 ): 1.0000 0.0000 0.0000 1.0000
web #ff00: 1.0000 1.0000 0.0000 0.0000
web #ff000: IllegalArgumentException
web 0x: IllegalArgumentException
web #: IllegalArgumentException
web f00: 1.0000 0.0000 0.0000 1.0000
web abc: 0.6667 0.7333 0.8000 1.0000
web 1234: 0.0667 0.1333 0.2000 0.2667
web transparent : IllegalArgumentException
web rgb(255,0,0) : 1.0000 0.0000 0.0000 1.0000
paint radial-gradient(radius 50%, red, blue): radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 0.0% 0.0%, radius 50.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint radial-gradient(center 20% 30%, radius 50%, red, blue): radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 20.0% 30.0%, radius 50.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint radial-gradient(radius 10px, red, blue): radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 0.0px 0.0px, radius 10.0px, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint radial-gradient(center 5px 6px, radius 10px, reflect, red, blue): radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 5.0px 6.0px, radius 10.0px, reflect, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint linear-gradient(to left, red, blue): linear-gradient(from 100.0% 0.0% to 0.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint linear-gradient(to top, red, blue): linear-gradient(from 0.0% 100.0% to 0.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint linear-gradient(to top left, red, blue): linear-gradient(from 100.0% 100.0% to 0.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint linear-gradient(from 10% 20% to 30% 40%, red, blue): linear-gradient(from 10.0% 20.0% to 30.0% 40.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint linear-gradient(to right, repeat, red 10px, blue 20px): IllegalArgumentException
paint linear-gradient(red 50%, blue 50%): linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 50.0%, 0x0000ffff 50.0%, 0x0000ffff 100.0%)
paint linear-gradient(to right, red, green, blue, white): linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0x008000ff 33.33333333333333%, 0x0000ffff 66.66666666666666%, 0xffffffff 100.0%)
paint linear-gradient(to right, red): linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
paint linear-gradient(to right): IllegalArgumentException
paint linear-gradient(45deg, red, blue): IllegalArgumentException
paint radial-gradient(red, blue): IllegalArgumentException
paint linear-gradient(to right, rgb(1,2,3), #0f0 30%): linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0x010203ff 0.0%, 0x00ff00ff 30.0%, 0x00ff00ff 100.0%)
paint  red: IllegalArgumentException
paint RED: 0xff0000ff
paint linear-gradient( to right , red , blue ): linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
paint LINEAR-GRADIENT(to right, red, blue): IllegalArgumentException
Point2D: Point2D [x = 0.6, y = 0.8] | Point2D [x = 0.0, y = 0.0] | Point2D [x = 0.7071067811865475, y = 0.7071067811865475] | NaN | 0.0 | 180.0 | 45.00000000000001 | Point3D [x = 0.0, y = 0.0, z = -2.0] | Point2D [x = 3.0, y = 6.0] | -32499129
)fx";

    using namespace cnaui;
    using cnaui::detail::javaText;
    using geometry::BoundingBox;
    using geometry::Insets;
    using geometry::Point2D;
    using scene::input::KeyCode;
    using scene::input::KeyCombination;
    using scene::paint::Color;
    using scene::paint::CycleMethod;
    using scene::paint::LinearGradient;
    using scene::paint::Paint;
    using scene::paint::RadialGradient;
    using scene::paint::Stop;
    using util::Duration;

    /// The line of JavaFX in a section ("# Color") with a name ("brighter"); every exception is "Exception" there.
    std::string javafx(const std::string& section, const std::string& name)
    {
        static const auto lines = [] {
            std::map<std::string, std::string> result;
            std::string all = std::string(JAVAFX) + "\n# more\n" + JAVAFX2, part;
            bool more = false;
            std::size_t from = 0;
            while (from < all.size())
            {
                auto to = all.find('\n', from);
                if (to == std::string::npos)
                    to = all.size();
                std::string line = all.substr(from, to - from);
                from = to + 1;
                // The text of an Affine has four lines.
                while (!line.empty() && line.back() == '[' && from < all.size())
                {
                    const auto end = all.find("\n]", from);
                    line += all.substr(from - 1, end + 2 - (from - 1));
                    from = end + 3;
                }
                if (line == "# more")
                    more = true;
                else if (line.starts_with("# "))
                    part = (more ? "2 " : "") + line.substr(2);
                else if (const auto colon = line.find(": "); colon != std::string::npos)
                    result[part + "/" + line.substr(0, colon)] = std::regex_replace(line.substr(colon + 2), std::regex(R"(\b\w+Exception\b)"), "Exception");
            }
            return result;
        }();
        const auto found = lines.find(section + "/" + name);
        return found != lines.end() ? found->second : "(JavaFX has no line " + section + "/" + name + ")";
    }
    std::string tryIt(const std::function<std::string()>& action)
    {
        try
        {
            return action();
        }
        catch (const std::exception&)
        {
            return "Exception";
        }
    }
    std::string truth(bool value) { return value ? "true" : "false"; }
    std::string c(const Color& x) { return std::format("{:.4f} {:.4f} {:.4f} {:.4f}", x.getRed(), x.getGreen(), x.getBlue(), x.getOpacity()); }
    std::string list(const std::vector<Stop>& stops)
    {
        std::string text = "[";
        for (const auto& stop : stops)
            text += (text.size() > 1 ? ", " : "") + stop.toString();
        return text + "]";
    }
}

#define SAME(section, name, value) EXPECT_EQ(std::string(value), javafx(section, name)) << section << " / " << name

TEST(ValuesLikeJavaFX, Geometry)
{
    const char* s = "geometry";
    SAME(s, "Point2D", Point2D(1, 2.5).toString());
    SAME(s, "Point2D ops", javaText(Point2D(3, 4).magnitude()) + " " + Point2D(3, 4).normalize().toString() + " " + javaText(Point2D(1, 0).angle(Point2D(0, 1))) + " " +
                               Point2D(1, 2).midpoint(Point2D(3, 6)).toString() + " " + javaText(Point2D(1, 2).dotProduct(3, 4)) + " " + javaText(Point2D(0, 0).distance(3, 4)));
    SAME(s, "Point2D angle 3", javaText(Point2D(0, 0).angle(Point2D(1, 0), Point2D(1, 1))));
    SAME(s, "Point2D interpolate", Point2D(0, 0).interpolate(Point2D(10, 20), 0.25).toString());
    SAME(s, "Insets", Insets(1, 2, 3, 4).toString());
    SAME(s, "Insets one", Insets(5).toString());
    SAME(s, "Insets EMPTY", Insets::EMPTY.toString());
    SAME(s, "BoundingBox", BoundingBox(1, 2, 30, 40).toString());
    const BoundingBox box(1, 2, 30, 40);
    SAME(s, "BoundingBox ops", javaText(box.getMaxX()) + " " + javaText(box.getCenterY()) + " " + truth(box.contains(31, 42)) + " " + truth(box.contains(31.1, 42)) + " " +
                                   truth(box.intersects(31, 42, 5, 5)) + " " + truth(box.intersects(31.5, 42, 5, 5)) + " " + truth(BoundingBox(0, 0, -1, -1).isEmpty()) + " " +
                                   truth(BoundingBox(0, 0, 0, 0).isEmpty()) + " " + truth(BoundingBox(0, 0, 0, 0).contains(0, 0)));
    // A Rectangle2D is the same class here: it writes itself as a BoundingBox, touching rectangles intersect, and a
    // negative size is an empty box, not an error.
    EXPECT_EQ(geometry::Rectangle2D(1, 2, 30, 40).toString(), BoundingBox(1, 2, 30, 40).toString());
    EXPECT_TRUE(geometry::Rectangle2D(1, 2, 30, 40).contains(geometry::Rectangle2D(1, 2, 30, 40)));
    SAME(s, "Dimension2D", geometry::Dimension2D(3, 4.5).toString());
    EXPECT_EQ(geometry::Pos(geometry::Pos::BOTTOM_RIGHT).getHpos(), geometry::HPos::RIGHT);
    EXPECT_EQ(geometry::Pos(geometry::Pos::BASELINE_CENTER).getVpos(), geometry::VPos::BASELINE);
}

TEST(ValuesLikeJavaFX, Colors)
{
    const char* s = "Color";
    SAME(s, "toString", Color::RED.toString() + " " + Color::color(0.2, 0.4, 0.6, 0.5).toString() + " " + Color::TRANSPARENT.toString() + " " + Color::web("#abc").toString() + " " +
                            Color::rgb(1, 2, 3).toString());
    for (const char* text : {"red", "RED", "#f00", "#ff0000", "#ff000080", "0xff0000", "0xff000080", "ff0000", "rgb(255,0,0)", "rgb(100%,0%,0%)", "rgba(255,0,0,0.5)", "hsl(120,100%,50%)",
                             "hsla(120,100%,50%,0.3)", "transparent", "#12", "nothing", "", " red ", "rgb(300,0,0)", "hsl(480, 50%, 25%)", "lightgoldenrodyellow", "grey", "#FFF8"})
        SAME(s, std::string("web ") + text, tryIt([&] { return c(Color::web(text)); }));
    SAME(s, "web with opacity", c(Color::web("#336699", 0.25)) + " | " + c(Color::web("rgba(255,0,0,0.5)", 0.5)));
    SAME(s, "hsb", c(Color::hsb(210, 0.5, 0.8)) + " | " + c(Color::hsb(-30, 1, 1)) + " | " + c(Color::hsb(390, 1, 0.5, 0.5)));
    const Color base = Color::web("#336699");
    SAME(s, "components", std::format("{:.4f} {:.4f} {:.4f}", base.getHue(), base.getSaturation(), base.getBrightness()));
    SAME(s, "grey components", std::format("{:.4f} {:.4f} {:.4f}", Color::GRAY.getHue(), Color::GRAY.getSaturation(), Color::GRAY.getBrightness()));
    SAME(s, "brighter", c(base.brighter()) + " | " + c(Color::BLACK.brighter()) + " | " + c(Color::WHITE.brighter()));
    SAME(s, "darker", c(base.darker()) + " | " + c(Color::WHITE.darker()));
    SAME(s, "saturate", c(base.saturate()) + " | " + c(Color::GRAY.saturate()));
    SAME(s, "desaturate", c(base.desaturate()));
    SAME(s, "grayscale", c(base.grayscale()));
    SAME(s, "invert", c(base.invert()));
    SAME(s, "deriveColor", c(base.deriveColor(30, 0.5, 1.2, 0.5)) + " | " + c(Color::BLACK.deriveColor(0, 1, 2, 1)));
    SAME(s, "interpolate", c(Color::RED.interpolate(Color::BLUE, 0.25)) + " | " + c(Color::RED.interpolate(Color::BLUE, -1)) + " | " + c(Color::RED.interpolate(Color::BLUE, 2)));
    SAME(s, "gray", c(Color::gray(0.3)) + " | " + c(Color::grayRgb(128, 0.5)));
    SAME(s, "isOpaque", truth(Color::RED.isOpaque()) + " " + truth(Color::color(1, 0, 0, 0.99).isOpaque()));
    SAME(s, "out of range", tryIt([] { return c(Color::color(1.5, 0, 0)); }) + " " + tryIt([] { return c(Color::rgb(256, 0, 0)); }) + " " + tryIt([] { return c(Color::color(0, 0, 0, -0.1)); }));
    SAME(s, "equals", truth(Color::RED == Color::web("#ff0000")) + " " + truth(Color::RED == Color::color(1, 0, 0, 0.5)));
}

TEST(ValuesLikeJavaFX, Paints)
{
    const char* s = "Paint";
    SAME(s, "Stop", Stop(0.5, Color::RED).toString());
    SAME(s, "LinearGradient", LinearGradient(0, 0, 1, 0, true, CycleMethod::NO_CYCLE, Stop(0, Color::RED), Stop(1, Color::BLUE)).toString());
    SAME(s, "LinearGradient reflect", LinearGradient(0, 0, 10, 20, false, CycleMethod::REFLECT, Stop(0.2, Color::RED), Stop(0.8, Color::BLUE)).toString());
    SAME(s, "RadialGradient", RadialGradient(45, 0.3, 0.5, 0.5, 0.7, true, CycleMethod::REPEAT, Stop(0, Color::RED), Stop(1, Color::BLUE)).toString());
    for (const char* text : {"linear-gradient(to right, red, blue)", "linear-gradient(to bottom right, red 20%, blue 80%)", "linear-gradient(from 0px 0px to 10px 20px, reflect, red, green 30%, blue)",
                             "radial-gradient(radius 50%, red, blue)", "radial-gradient(focus-angle 45deg, focus-distance 30%, center 50% 50%, radius 70%, repeat, red, blue)",
                             "linear-gradient(red, blue)", "red", "#00ff0080"})
        SAME(s, std::string("valueOf ") + text, tryIt([&] { return Paint::valueOf(text).toString(); }));
    SAME(s, "gradient stops normalised", list(LinearGradient(0, 0, 1, 0, true, CycleMethod::NO_CYCLE, Stop(0.3, Color::RED), Stop(0.6, Color::BLUE)).getStops()));
    SAME(s, "gradient no stops", list(LinearGradient(0, 0, 1, 0, true, CycleMethod::NO_CYCLE, std::vector<Stop>()).getStops()));
    SAME(s, "gradient unordered",
         list(LinearGradient(0, 0, 1, 0, true, CycleMethod::NO_CYCLE, Stop(0.8, Color::RED), Stop(0.2, Color::BLUE), Stop(0.2, Color::GREEN)).getStops()));
}

TEST(ValuesLikeJavaFX, Durations)
{
    const char* s = "Duration";
    SAME(s, "toString", Duration::millis(1500).toString() + " | " + Duration::seconds(2).toString() + " | " + Duration::ZERO.toString() + " | " + Duration::INDEFINITE.toString() + " | " +
                            Duration::UNKNOWN.toString() + " | " + Duration::minutes(1.5).toString() + " | " + Duration::hours(1).toString());
    for (const char* text : {"1.5s", "250ms", "2m", "1h", "10", "s", "1.5 s", "-3s", "1e3ms", "0.5h", "indefinite", ""})
        SAME(s, std::string("valueOf ") + text, tryIt([&] { return Duration::valueOf(text).toString(); }));
    const Duration d = Duration::seconds(90);
    SAME(s, "conversions", javaText(d.toMillis()) + " " + javaText(d.toSeconds()) + " " + javaText(d.toMinutes()) + " " + javaText(d.toHours()));
    SAME(s, "arithmetic", d.add(Duration::millis(500)).toString() + " | " + d.subtract(Duration::minutes(2)).toString() + " | " + d.multiply(2).toString() + " | " + d.divide(4).toString() + " | " +
                              d.negate().toString() + " | " + d.divide(Duration::seconds(30)).toString());
    SAME(s, "compare", truth(d.lessThan(Duration::minutes(2))) + " " + truth(d.greaterThanOrEqualTo(Duration::seconds(90))) + " " + std::to_string(d.compareTo(Duration::ONE)) + " " +
                           truth(Duration::INDEFINITE.isIndefinite()) + " " + truth(Duration::UNKNOWN.isUnknown()) + " " + truth(Duration::INDEFINITE.greaterThan(d)) + " " +
                           truth(Duration::UNKNOWN == Duration::UNKNOWN) + " " + truth(Duration::UNKNOWN.lessThan(d)) + " " + truth(Duration::UNKNOWN.greaterThan(d)));
    SAME(s, "indefinite arithmetic", Duration::INDEFINITE.add(d).toString() + " | " + Duration::INDEFINITE.subtract(Duration::INDEFINITE).toString() + " | " +
                                         Duration::INDEFINITE.multiply(0).toString() + " | " + Duration::UNKNOWN.add(d).toString() + " | " + Duration::INDEFINITE.negate().toString() + " | " +
                                         Duration::ZERO.divide(0).toString());
}

TEST(ValuesLikeJavaFX, KeyCombinations)
{
    const char* s = "KeyCombination";
    using scene::input::KeyCharacterCombination;
    using scene::input::KeyCodeCombination;
    using scene::input::KeyEvent;
    const auto describe = [](const KeyCombination& k) {
        return std::string(k.getName().ends_with("'") ? "KeyCharacterCombination" : "KeyCodeCombination") + " name '" + k.getName() + "' display '" + k.getDisplayText() + "' toString '" + k.toString() + "'";
    };
    for (const char* text : {"Ctrl+S", "ctrl+s", "Shortcut+Shift+Z", "Alt+F4", "Ctrl+Alt+Delete", "Shift+Ctrl+A", "Meta+Q", "F5", "Ctrl+'+'", "Ctrl+Plus", "Ctrl+Add", "Shift+Tab", "Ctrl+Page Up",
                             "Ctrl+1", "Ctrl+Space", "Ignore Shift+Ctrl+A", "Ctrl+Ctrl+A", "Ctrl+", "Ctrl+NoSuchKey", "Ctrl+A+B", "", "Ctrl+Enter", "Alt+Left",
                             "Ctrl+Comma", "Ctrl+,", "Ctrl+Numpad 5", "Ctrl+ß"})
        SAME(s, std::string("valueOf ") + text, tryIt([&] { return describe(KeyCombination::valueOf(text)); }));
    const KeyCodeCombination save(KeyCode::S, KeyCombination::CONTROL_DOWN, KeyCombination::SHIFT_ANY);
    const auto value = [](KeyCombination::ModifierValue v) { return v == KeyCombination::ModifierValue::ANY ? "ANY" : v == KeyCombination::ModifierValue::DOWN ? "DOWN" : "UP"; };
    SAME(s, "code combination", save.getName() + " | " + save.getDisplayText() + " | " + value(save.getShift()) + " " + value(save.getControl()) + " " + value(save.getAlt()) + " " +
                                    value(save.getMeta()) + " " + value(save.getShortcut()));
    const auto key = [](bool shift, bool control, bool alt) { return KeyEvent(KeyEvent::KEY_PRESSED, "", "", KeyCode::S, shift, control, alt, false); };
    SAME(s, "match", truth(save.match(key(true, true, false))) + " " + truth(save.match(key(false, true, false))) + " " + truth(save.match(key(false, true, true))) + " " +
                         truth(save.match(key(false, false, false))));
    const KeyCharacterCombination plus("+", KeyCombination::CONTROL_DOWN);
    SAME(s, "character combination", plus.getName() + " | " + plus.getDisplayText() + " | " + plus.getCharacter());
    SAME(s, "equals", truth(KeyCombination::valueOf("Ctrl+S") == KeyCombination::keyCombination("Ctrl+S")) + " " +
                          truth(KeyCombination::valueOf("Ctrl+Shift+S") == KeyCombination::valueOf("Shift+Ctrl+S")) + " " +
                          truth(KeyCodeCombination(KeyCode::S, KeyCombination::CONTROL_DOWN) == KeyCombination::valueOf("Ctrl+S")));
    SAME(s, "no key", KeyCombination::NO_MATCH.getName() + "|" + KeyCombination::NO_MATCH.getDisplayText() + "|");
    SAME(s, "duplicate modifier", tryIt([] { return KeyCodeCombination(KeyCode::S, KeyCombination::CONTROL_DOWN, KeyCombination::CONTROL_ANY).getName(); }));
    // A combination of the key UNDEFINED is "no combination" here, where JavaFX has null; there it is an error.
    EXPECT_EQ(tryIt([] { return KeyCodeCombination(KeyCode::SHIFT).getName(); }) + " " + tryIt([] { return KeyCodeCombination(KeyCode::UNDEFINED).getName(); }), "Exception ");
    // The names of the enumerators and "Escape" are keys here; JavaFX takes them as characters that no key types.
    EXPECT_EQ(describe(KeyCombination::valueOf("Ctrl+PAGE_UP")), "KeyCodeCombination name 'Ctrl+Page Up' display 'Ctrl+Page Up' toString 'Ctrl+Page Up'");
    EXPECT_EQ(describe(KeyCombination::valueOf("Ctrl+Digit1")), "KeyCodeCombination name 'Ctrl+1' display 'Ctrl+1' toString 'Ctrl+1'");
    EXPECT_EQ(describe(KeyCombination::valueOf("Ctrl+Escape")), "KeyCodeCombination name 'Ctrl+Esc' display 'Ctrl+Escape' toString 'Ctrl+Esc'");

    // More of them, with the five modifiers as letters: Up, Down or Any.
    const char* s2 = "2 keys";
    const auto letters = [](const KeyCombination& k) {
        const auto letter = [](KeyCombination::ModifierValue v) { return v == KeyCombination::ModifierValue::ANY ? 'A' : v == KeyCombination::ModifierValue::DOWN ? 'D' : 'U'; };
        return std::string("name '") + k.getName() + "' display '" + k.getDisplayText() + "' " + (k.getName().ends_with("'") ? "KeyCharacter " : "KeyCode ") + letter(k.getShift()) +
               letter(k.getControl()) + letter(k.getAlt()) + letter(k.getMeta()) + letter(k.getShortcut());
    };
    for (const char* text : {"Ctrl+Alt+Shift+Meta+X", "Meta+Shift+Alt+Ctrl+X", "Shortcut+Alt+Shift+X", "Shortcut+Ctrl+X", "Ctrl+enter", "Ctrl+ENTER", "Ctrl+page up", "Ctrl+Esc", "ctrl+SHIFT+a", "CTRL+A",
                             "Ignore Ctrl+Ignore Alt+A", "Ignore Shortcut+A", "Shift+'A'", "Ctrl+'a'", "'x'", "x", "X", "Ctrl + S", " Ctrl+S ", "Ctrl+S ", "Ctrl+Shift", "Shift", "Ctrl+'", "Ctrl+''",
                             "Ctrl+'ab'", "Alt+Shortcut+Ignore Shift+F1", "Ctrl+Undefined", "Ctrl+Windows", "Ctrl+Backspace", "Ctrl+Back Space", "Ctrl+Caps Lock", "Ctrl+Numpad Left", "Ctrl+Minus",
                             "Ctrl+-", "Ctrl+Equals", "Ctrl+=", "Ctrl+Slash", "Ctrl+/", "Ctrl+Period", "Ctrl+.", "Ctrl+A,B", "Ctrl+Ampersand", "Ctrl+0", "Ctrl+Numpad 0"})
        SAME(s2, std::string("valueOf ") + text, tryIt([&] { return letters(KeyCombination::valueOf(text)); }));
    using V = KeyCombination::ModifierValue;
    SAME(s2, "shortcut code", letters(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_DOWN)) + " | " + letters(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_ANY)) + " | " +
                                  tryIt([&] { return letters(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_DOWN, KeyCombination::CONTROL_DOWN)); }) + " | " +
                                  letters(KeyCodeCombination(KeyCode::S, V::DOWN, V::UP, V::ANY, V::UP, V::UP)));
    const KeyCodeCombination shortcut(KeyCode::S, KeyCombination::SHORTCUT_DOWN);
    const auto pressed = [](const auto& type, KeyCode code, bool control, bool meta) { return KeyEvent(type, "", "", code, false, control, false, meta); };
    SAME(s2, "shortcut match", truth(shortcut.match(pressed(KeyEvent::KEY_PRESSED, KeyCode::S, true, false))) + " " + truth(shortcut.match(pressed(KeyEvent::KEY_PRESSED, KeyCode::S, false, true))) + " " +
                                   truth(shortcut.match(pressed(KeyEvent::KEY_PRESSED, KeyCode::S, true, true))) + " " + truth(shortcut.match(pressed(KeyEvent::KEY_RELEASED, KeyCode::S, true, false))) +
                                   " " + truth(shortcut.match(pressed(KeyEvent::KEY_TYPED, KeyCode::UNDEFINED, true, false))));
    SAME(s2, "shortcut with ctrl any", letters(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_DOWN, KeyCombination::CONTROL_ANY)));
    SAME(s2, "equals", truth(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_DOWN) == KeyCodeCombination(KeyCode::S, KeyCombination::CONTROL_DOWN)) + " " +
                           truth(KeyCombination::valueOf("Ctrl+'s'") == KeyCharacterCombination("s", KeyCombination::CONTROL_DOWN)) + " " +
                           truth(KeyCombination::valueOf("Ctrl+S") == KeyCombination::valueOf("Ctrl+'S'")) + " " +
                           truth(KeyCodeCombination(KeyCode::S, KeyCombination::SHIFT_ANY) == KeyCodeCombination(KeyCode::S)));
    // Every key: its name, and what a menu shows for it where that is something else.
    const std::string allNames = javafx(s2, "names");
    std::string shownUnlike;
    int keys = 0;
    for (std::size_t from = 0; from < allNames.size();)
    {
        const auto equals = allNames.find('=', from), end = allNames.find(';', equals);
        const std::string enumerator = allNames.substr(from, equals - from), name = allNames.substr(equals + 1, end - equals - 1);
        from = end + 1;
        ++keys;
        KeyCode code = KeyCode::UNDEFINED;
        try
        {
            code = KeyCombination::valueOf(enumerator).getCode();
        }
        catch (const std::exception&)
        {
            // a modifier, which cannot be the key of a combination
            code = KeyCode::getKeyCode(name);
        }
        if (enumerator == "UNDEFINED")
            continue;
        EXPECT_EQ(std::string(code.toString()), enumerator);
        EXPECT_EQ(std::string(code.getName()), name) << enumerator;
        const std::string display = tryIt([&] { return KeyCodeCombination(code).getDisplayText(); });
        if (display != name)
            shownUnlike += enumerator + "=" + (display == "Exception" ? "IllegalArgumentException" : display) + " ";
    }
    EXPECT_GT(keys, 200);
    std::string expected = std::regex_replace(javafx(s2, "display text unlike the name"), std::regex("Exception"), "IllegalArgumentException");
    expected = std::regex_replace(expected, std::regex("UNDEFINED=IllegalArgumentException "), ""); // no combination here, see above
    EXPECT_EQ(shownUnlike, expected);
    std::string names;
    for (const KeyCode k : {KeyCode::A, KeyCode::DIGIT1, KeyCode::NUMPAD5, KeyCode::ENTER, KeyCode::ESCAPE, KeyCode::SPACE, KeyCode::PAGE_UP, KeyCode::BACK_SPACE, KeyCode::DELETE, KeyCode::F12,
                            KeyCode::LEFT, KeyCode::KP_LEFT, KeyCode::COMMA, KeyCode::PLUS, KeyCode::ADD, KeyCode::SUBTRACT, KeyCode::MINUS, KeyCode::EQUALS, KeyCode::SLASH, KeyCode::BACK_SLASH,
                            KeyCode::OPEN_BRACKET, KeyCode::QUOTE, KeyCode::BACK_QUOTE, KeyCode::SEMICOLON, KeyCode::PERIOD, KeyCode::CAPS, KeyCode::SHIFT, KeyCode::CONTROL, KeyCode::ALT,
                            KeyCode::META, KeyCode::WINDOWS, KeyCode::CONTEXT_MENU, KeyCode::TAB, KeyCode::HOME, KeyCode::INSERT, KeyCode::PRINTSCREEN, KeyCode::NUM_LOCK, KeyCode::UNDEFINED,
                            KeyCode::MULTIPLY, KeyCode::DECIMAL, KeyCode::ALT_GRAPH, KeyCode::PAUSE})
        names += std::string(k.toString()) + "='" + std::string(k.getName()) + "'/" + (k.getChar().empty() ? "" : std::to_string(k.getCode())) + (k.isLetterKey() ? "L" : "") + (k.isDigitKey() ? "D" : "") +
                 (k.isArrowKey() ? "A" : "") + (k.isNavigationKey() ? "N" : "") + (k.isModifierKey() ? "M" : "") + (k.isFunctionKey() ? "F" : "") + (k.isKeypadKey() ? "K" : "") +
                 (k.isWhitespaceKey() ? "W" : "") + (k.isMediaKey() ? "E" : "") + " ";
    SAME(s, "KeyCode", names);
    // An unknown name is UNDEFINED here, where JavaFX has null.
    const auto code = [](const char* name) { const auto k = KeyCode::getKeyCode(name); return k == KeyCode::UNDEFINED ? std::string("null") : std::string(k.toString()); };
    SAME(s, "getKeyCode", code("Enter") + " " + code("Page Up") + " " + code("enter") + " " + code("A") + " " + code("Nothing"));
}

TEST(ValuesLikeJavaFX, Converters)
{
    const char* s = "converters";
    using namespace util::converter;
    // Where JavaFX returns null for an empty text, the converters of CNAUI return the default value of the type.
    EXPECT_EQ(IntegerStringConverter().toString(42) + " | " + std::to_string(IntegerStringConverter().fromString(" 17 ")) + " | " + std::to_string(IntegerStringConverter().fromString("")) + " | " +
                  tryIt([] { return std::to_string(IntegerStringConverter().fromString("x")); }) + " | " + tryIt([] { return std::to_string(IntegerStringConverter().fromString("1.5")); }),
              "42 | 17 | 0 | Exception | Exception");
    const DoubleStringConverter number;
    SAME(s, "Double", number.toString(1.5) + " | " + number.toString(100.0) + " | " + number.toString(1e10) + " | " + number.toString(1.0 / 3) + " | " + javaText(number.fromString(" 2.50 ")) + " | " +
                          javaText(number.fromString("1e3")) + " | " + tryIt([&] { return javaText(number.fromString("1,5")); }) + " | " + number.toString(1e-5) + " | " + number.toString(std::nan("")) +
                          " | " + number.toString(1234567.125));
    SAME(s, "Float", FloatStringConverter().toString(1.5F) + " | " + FloatStringConverter().toString(0.1F) + " | " + javaText(FloatStringConverter().fromString("2.25")));
    SAME(s, "Long", LongStringConverter().toString(123456789012LL) + " | " + std::to_string(LongStringConverter().fromString("-5")));
    SAME(s, "Short Byte", ShortStringConverter().toString(7) + " | " + std::to_string(ByteStringConverter().fromString("12")) + " | " +
                              tryIt([] { return std::to_string(ByteStringConverter().fromString("300")); }));
    const BooleanStringConverter truths;
    EXPECT_EQ(truths.toString(true) + " | " + truth(truths.fromString("TRUE")) + " | " + truth(truths.fromString("yes")) + " | " + truth(truths.fromString(" true ")) + " | " + truth(truths.fromString("")),
              "true | true | false | true | false"); // JavaFX: null for the empty text
    EXPECT_EQ(CharacterStringConverter().toString('x') + " | " + std::string(1, CharacterStringConverter().fromString(" ab ")), "x | a");
    EXPECT_EQ(DefaultStringConverter().toString("a b") + " | " + DefaultStringConverter().fromString(" a ") + "|", "a b |  a |");
    const NumberStringConverter n;
    EXPECT_EQ(n.toString(1234567.891) + " | " + n.toString(0.5) + " | " + n.toString(42) + " | " + n.toString(-1234.5678) + " | " + javaText(n.fromString("1,234.5")) + " | " +
                  javaText(n.fromString(" 12 ")) + " | " + javaText(n.fromString("")) + " | " + tryIt([&] { return javaText(n.fromString("abc")); }) + " | " + n.toString(1e-4) + " | " +
                  n.toString(123456789012345.0),
              "1,234,567.891 | 0.5 | 42 | -1,234.568 | 1234.5 | 12.0 | 0.0 | Exception | 0 | 123,456,789,012,345"); // JavaFX: 12 and null, because it returns a Number
    const NumberStringConverter pattern("#,##0.00");
    EXPECT_EQ(pattern.toString(1234.5) + " | " + pattern.toString(0.126) + " | " + pattern.toString(-3) + " | " + javaText(pattern.fromString("1,234.50")) + " | " +
                  NumberStringConverter("0.###").toString(1.23456) + " | " + NumberStringConverter("000").toString(7) + " | " + NumberStringConverter("#.#").toString(2.0) + " | " +
                  NumberStringConverter("0.0%").toString(0.256),
              "1,234.50 | 0.13 | -3.00 | 1234.5 | 1.235 | 007 | 2 | 25.6%");
    const PercentageStringConverter percent;
    EXPECT_EQ(percent.toString(0.256) + " | " + percent.toString(1) + " | " + percent.toString(0.005) + " | " + javaText(percent.fromString("25%")) + " | " + percent.toString(12.5),
              "26% | 100% | 0% | 0.25 | 1,250%");
    const CurrencyStringConverter money;
    EXPECT_EQ(money.toString(1234.5) + " | " + money.toString(-3) + " | " + money.toString(0.126) + " | " + javaText(money.fromString("$1,234.50")), "$1,234.50 | -$3.00 | $0.13 | 1234.5");
}

TEST(ValuesLikeJavaFX, Transforms)
{
    const char* s = "transforms";
    using namespace scene::transform;
    SAME(s, "Translate", Translate(1, 2).toString());
    SAME(s, "Scale", Scale(2, 3, 10, 20).toString());
    SAME(s, "Rotate", Rotate(30, 5, 6).toString());
    SAME(s, "Shear", Shear(0.5, 0.25).toString());
    Affine a;
    a.appendRotation(90, 10, 0);
    a.appendTranslation(5, 0);
    // JavaFX has -0.0 in one place of this matrix, which is 0.0 here.
    EXPECT_EQ(a.toString(), std::regex_replace(javafx(s, "Affine"), std::regex("-0\\.0,"), "0.0,"));
    EXPECT_EQ(std::format("{:.3f} {:.3f} {:.3f} {:.3f} {:.3f} {:.3f}", a.getMxx(), a.getMxy(), a.getTx(), a.getMyx(), a.getMyy(), a.getTy()), "0.000 -1.000 10.000 1.000 0.000 -5.000");
    // A quarter turn is exact here: JavaFX has 6.123233995736766E-17 for the 0.0 of the fifth point.
    EXPECT_EQ(Rotate(90, 10, 0).transform(20, 0).toString() + " | " + Scale(2, 3, 10, 20).transform(11, 22).toString() + " | " + tryIt([] { return Scale(2, 4).inverseTransform(10, 20).toString(); }) +
                  " | " + tryIt([] { return Scale(0, 1).inverseTransform(1, 1).toString(); }) + " | " + Rotate(90).deltaTransform(1, 0).toString() + " | " + Translate(5, 6).deltaTransform(1, 2).toString(),
              "Point2D [x = 10.0, y = 10.0] | Point2D [x = 12.0, y = 26.0] | Point2D [x = 5.0, y = 5.0] | Exception | Point2D [x = 0.0, y = 1.0] | Point2D [x = 1.0, y = 2.0]");
    SAME(s, "concatenation", Translate(10, 0).createConcatenation(Scale(2, 2))->transform(1, 1).toString() + " | " + Scale(2, 2).createConcatenation(Translate(10, 0))->transform(1, 1).toString() +
                                 " | " + tryIt([] { return Rotate(45).createInverse()->toString(); }) + " | " + truth(Translate(1, 2).isIdentity()) + " " + truth(Translate(0, 0).isIdentity()) + " " +
                                 truth(Rotate(30).isType2D()) + " " + javaText(Rotate(30).determinant()) + " " + javaText(Scale(2, 3).determinant()));
    EXPECT_EQ(Rotate(90).transform(BoundingBox(0, 0, 10, 20)).toString() + " | " + Scale(2, 2, 5, 5).transform(BoundingBox(0, 0, 10, 20)).toString(),
              std::regex_replace(javafx(s, "bounds"), std::regex("10\\.000000000000002"), "10.0")); // exact here
    SAME(s, "similarTo", truth(Translate(1, 2).similarTo(Translate(1.05, 2), BoundingBox(0, 0, 10, 10), 0.1)) + " " + truth(Translate(1, 2).similarTo(Translate(1.5, 2), BoundingBox(0, 0, 10, 10), 0.1)));

    // The kinds of the results.
    const char* s2 = "2 transforms";
    const Translate translate(3, 4);
    const Scale scale(2, 4), pivoted(2, 4, 10, 20);
    const Rotate rotate(30), turned(30, 5, 6);
    for (const Transform* each : {static_cast<const Transform*>(&translate), static_cast<const Transform*>(&scale), static_cast<const Transform*>(&pivoted), static_cast<const Transform*>(&rotate),
                                  static_cast<const Transform*>(&turned)})
        SAME(s2, "inverse of " + each->toString(), each->createInverse()->toString());
    EXPECT_THROW((void)Scale(0, 1).createInverse(), NonInvertibleTransformException);
    EXPECT_EQ(Shear(0.5, 0.25).createInverse()->toString(), "Affine [\n\t1.1428571428571428, -0.5714285714285714, 0.0, 0.0\n\t-0.2857142857142857, 1.1428571428571428, 0.0, 0.0\n\t0.0, 0.0, 1.0, 0.0\n]");
    // Of the concatenations JavaFX writes the fourth and the last as a Scale with a pivot; they are an Affine with the same matrix here.
    EXPECT_EQ(Translate(1, 2).createConcatenation(Translate(3, 4))->toString() + " | " + Scale(2, 2).createConcatenation(Scale(3, 3))->toString() + " | " +
                  Rotate(10).createConcatenation(Rotate(20))->toString() + " | " + Rotate(10, 1, 1).createConcatenation(Rotate(20, 1, 1))->toString() + " | " +
                  Scale(2, 2, 1, 1).createConcatenation(Scale(3, 3, 1, 1))->toString(),
              "Translate [x=4.0, y=6.0, z=0.0] | Scale [x=6.0, y=6.0, z=1.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0] | Rotate [angle=30.0, pivotX=0.0, pivotY=0.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = "
              "1.0]] | Rotate [angle=30.0, pivotX=1.0, pivotY=1.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Scale [x=6.0, y=6.0, z=1.0, pivotX=1.0, pivotY=1.0, pivotZ=0.0]");
    EXPECT_EQ(Translate(1, 2).createConcatenation(Scale(2, 2))->transform(3, 4), geometry::Point2D(7, 10));
    EXPECT_EQ(Rotate(30, 5, 6).clone()->toString(), Rotate(30, 5, 6).toString());
    EXPECT_EQ(Transform::translate(1, 2)->toString() + " | " + Transform::rotate(30, 1, 2)->toString() + " | " + Transform::scale(2, 3)->toString() + " | " + Transform::shear(1, 2)->toString(),
              "Translate [x=1.0, y=2.0, z=0.0] | Rotate [angle=30.0, pivotX=1.0, pivotY=2.0, pivotZ=0.0, axis=Point3D [x = 0.0, y = 0.0, z = 1.0]] | Scale [x=2.0, y=3.0, z=1.0, pivotX=0.0, pivotY=0.0, "
              "pivotZ=0.0] | Shear [x=1.0, y=2.0, pivotX=0.0, pivotY=0.0]");
}

TEST(ValuesLikeJavaFX, MoreTextsOfColorsPaintsAndDurations)
{
    const char* s = "2 other";
    const auto duration = [](const char* text) { return tryIt([&] { return Duration::valueOf(text).toString(); }); };
    SAME(s, "Duration valueOf", duration("+3s") + " | " + duration(".5s") + " | " + duration("5.s") + " | " + duration("1S") + " | " + duration("1MS") + " | " + duration(" 1s") + " | " + duration("1s ") +
                                    " | " + duration("1.5.2s") + " | " + duration("--1s") + " | " + duration("1,5s") + " | " + duration("0x10ms") + " | " + duration("1d"));
    SAME(s, "Duration toString", Duration::millis(0.5).toString() + " | " + Duration::millis(1e10).toString() + " | " + Duration::millis(1.0 / 3).toString() + " | " + Duration::seconds(0.0).toString() +
                                     " | " + Duration(12.25).toString());
    for (const char* text : {"hsl(0,100%,50%)", "hsl(240,100%,100%)", "hsl(60,0%,50%)", "hsla(300,50%,50%,1)", "hsb(120,100%,50%)", "hsba(120,100%,50%,0.5)", "rgb(10,20,30)", "rgb(10.5,20,30)",
                             "rgb(10%, 20%, 30%)", "rgba(10,20,30,50%)", "rgb(-5,0,0)", "rgba(0,0,0,2)", "#FF0000", "#Ff0", "0XFF0000", "Red", "rED", "rgb(1,2)", "rgb(1,2,3,4)", "rgba(1,2,3)",
                             "hsl(120deg,100%,50%)", "RGB(255,0,0)", "rgb( 255 , 0 , 0 )", "#ff00", "#ff000", "0x", "#", "f00", "abc", "1234", "transparent ", "rgb(255,0,0) "})
        SAME(s, std::string("web ") + text, tryIt([&] { return c(Color::web(text)); }));
    for (const char* text : {"radial-gradient(radius 50%, red, blue)", "radial-gradient(center 20% 30%, radius 50%, red, blue)", "radial-gradient(radius 10px, red, blue)",
                             "radial-gradient(center 5px 6px, radius 10px, reflect, red, blue)", "linear-gradient(to left, red, blue)", "linear-gradient(to top, red, blue)",
                             "linear-gradient(to top left, red, blue)", "linear-gradient(from 10% 20% to 30% 40%, red, blue)", "linear-gradient(to right, repeat, red 10px, blue 20px)",
                             "linear-gradient(red 50%, blue 50%)", "linear-gradient(to right, red, green, blue, white)", "linear-gradient(to right, red)", "linear-gradient(to right)",
                             "linear-gradient(45deg, red, blue)", "radial-gradient(red, blue)", "linear-gradient(to right, rgb(1,2,3), #0f0 30%)", " red", "RED", "linear-gradient( to right , red , blue )",
                             "LINEAR-GRADIENT(to right, red, blue)"})
        SAME(s, std::string("paint ") + text, tryIt([&] { return Paint::valueOf(text).toString(); }));
    EXPECT_EQ(Point2D(3, 4).normalize().toString() + " | " + Point2D(0, 0).normalize().toString() + " | " + Point2D(1, 1).normalize().toString() + " | " + javaText(Point2D(0, 0).angle(1, 0)) + " | " +
                  javaText(Point2D(1, 1).angle(Point2D(1, 1))) + " | " + javaText(Point2D(1, 0).angle(-1, 0)) + " | " + Point2D(1, 2).multiply(3).toString(),
              "Point2D [x = 0.6, y = 0.8] | Point2D [x = 0.0, y = 0.0] | Point2D [x = 0.7071067811865475, y = 0.7071067811865475] | NaN | 0.0 | 180.0 | Point2D [x = 3.0, y = 6.0]");
}

// JavaFX 21, tools/javafx-probes/StopNormLab.java (stopnorm-fx.txt): a gradient puts its stops in order of their offsets
// as given and holds those to 0..1; of stops at one place only the last stays at 0, the first at 1, the first and the
// last between; the ends get the colours of their neighbours. A Stop keeps the offset it was given.
TEST(ValuesLikeJavaFX, StopsOfGradients)
{
    using cnaui::scene::paint::Color;
    using cnaui::scene::paint::CycleMethod;
    using cnaui::scene::paint::LinearGradient;
    using cnaui::scene::paint::RadialGradient;
    using cnaui::scene::paint::Stop;
    const Color R = Color::RED, B = Color::BLUE, L = Color::LIME, Y = Color::YELLOW;
    const std::vector<std::pair<std::string, std::vector<Stop>>> cases = {
        {"0.2 red, 0.1 blue", {Stop(0.2, R), Stop(0.1, B)}},
        {"0.5 red, 0.3 blue, 0.8 lime", {Stop(0.5, R), Stop(0.3, B), Stop(0.8, L)}},
        {"1.5 red, 1 blue", {Stop(1.5, R), Stop(1, B)}},
        {"-0.5 red, 0.5 blue", {Stop(-0.5, R), Stop(0.5, B)}},
        {"0 red, 0 blue, 1 lime", {Stop(0, R), Stop(0, B), Stop(1, L)}},
        {"0.3 red, 0.3 blue, 0.3 lime, 1 yellow", {Stop(0.3, R), Stop(0.3, B), Stop(0.3, L), Stop(1, Y)}},
        {"1 red, 1 blue, 1 lime", {Stop(1, R), Stop(1, B), Stop(1, L)}},
        {"0.5 red", {Stop(0.5, R)}},
        {"none", {}},
        {"2 red, 0.5 blue", {Stop(2, R), Stop(0.5, B)}},
        {"0.2 red, 2 blue, 0.8 lime", {Stop(0.2, R), Stop(2, B), Stop(0.8, L)}},
        {"0.3 red, 0.3 blue, 0.6 lime", {Stop(0.3, R), Stop(0.3, B), Stop(0.6, L)}},
    };
    std::string shown;
    for (const auto& [name, stops] : cases)
    {
        const LinearGradient g(0, 0, 0, 1, true, CycleMethod::NO_CYCLE, stops);
        const RadialGradient r(0, 0, 0.5, 0.5, 0.5, true, CycleMethod::NO_CYCLE, stops);
        shown += name + " ->";
        for (const auto& stop : g.getStops())
            shown += " " + stop.getColor().toString() + " " + cnaui::detail::javaText(stop.getOffset());
        shown += (r.getStops() == g.getStops() ? "" : " (radial differs)") + std::string("\n");
    }
    shown += "Stop(1.5).getOffset() = " + cnaui::detail::javaText(Stop(1.5, R).getOffset()) + ", Stop(-0.5) = " + cnaui::detail::javaText(Stop(-0.5, R).getOffset()) + "\n";
    EXPECT_EQ(shown, R"(0.2 red, 0.1 blue -> 0x0000ffff 0.0 0x0000ffff 0.1 0xff0000ff 0.2 0xff0000ff 1.0
0.5 red, 0.3 blue, 0.8 lime -> 0x0000ffff 0.0 0x0000ffff 0.3 0xff0000ff 0.5 0x00ff00ff 0.8 0x00ff00ff 1.0
1.5 red, 1 blue -> 0x0000ffff 0.0 0x0000ffff 1.0
-0.5 red, 0.5 blue -> 0xff0000ff 0.0 0x0000ffff 0.5 0x0000ffff 1.0
0 red, 0 blue, 1 lime -> 0x0000ffff 0.0 0x00ff00ff 1.0
0.3 red, 0.3 blue, 0.3 lime, 1 yellow -> 0xff0000ff 0.0 0xff0000ff 0.3 0x00ff00ff 0.3 0xffff00ff 1.0
1 red, 1 blue, 1 lime -> 0xff0000ff 0.0 0xff0000ff 1.0
0.5 red -> 0xff0000ff 0.0 0xff0000ff 1.0
none -> 0x00000000 0.0 0x00000000 1.0
2 red, 0.5 blue -> 0x0000ffff 0.0 0x0000ffff 0.5 0xff0000ff 1.0
0.2 red, 2 blue, 0.8 lime -> 0xff0000ff 0.0 0xff0000ff 0.2 0x00ff00ff 0.8 0x0000ffff 1.0
0.3 red, 0.3 blue, 0.6 lime -> 0xff0000ff 0.0 0xff0000ff 0.3 0x0000ffff 0.3 0x00ff00ff 0.6 0x00ff00ff 1.0
Stop(1.5).getOffset() = 1.5, Stop(-0.5) = -0.5
)");
}
