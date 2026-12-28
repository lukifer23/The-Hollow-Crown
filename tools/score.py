"""Original score in 6/8. Lower-case letters start on middle C. Dash holds."""
from pathlib import Path

# Root below middle C, open fifth, third, upper root, colour note.
chords = {
    "D": (38,45,54,50,64), "G": (43,50,59,55,69),
    "A": (45,52,61,57,71), "As": (45,52,62,57,71),
    "Bm": (47,54,62,59,73), "Em": (40,47,55,52,62),
    "F#m": (42,49,57,54,64), "C": (36,43,52,48,62),
    "Dm": (38,45,53,50,60), "F": (41,48,57,53,67),
    "Am": (45,52,60,57,67), "Bb": (46,53,62,58,72),
    "Gm": (43,50,58,55,65), "Cs": (36,43,53,48,62),
    "Es": (40,47,57,52,62), "Ds": (38,45,55,50,64),
    "Bs": (47,54,64,59,69), "Fs": (41,48,58,53,67),
}

# Each phrase has four bars. Rests leave room for the local soundscape.
phrases = {
    # A question from opposite banks. First the pipe, then Penny
    # answers from the brass with her two quick flashes.
    "hawker": ("Gm F Bb Am","g . bb D - a / a - f c - . / f . d f - g / a - e . . ."),
    "towboat": ("Dm Gm F C","d f a D - - / bb . a g d . / a g f - . c / e - g . . ."),
    "twolights": ("F C Dm Bb","a . a c - f / g . g e d c / d - a f - a / bb - f - . d"),
    "penny": ("Gm Dm Bb F","g d g . . bb / D - a f - a / bb - a f . d / c - f . . ."),
    # Three descending notes belong to the order. The visitor cuts the
    # second statement short and sends the last two notes back up the stairs.
    "decree": ("Dm Bb C Am", "D - a - e - / . . . f - - / c g - a g e / e - - - . ."),
    "petition": ("Dm Bb Gm Am", "D - a . . . / f - g a - - / . d g a - bb / a - - . . ."),
    "guest": ("Gm Bb C Dm", ". . d g - a / bb - a f - - / g - c e - a / D - - - . ."),
    "shadows": ("F Am Gm Dm", "a - c . f - / e - . c - e / g d - bb a g / f - e d - -"),
    # Return the three notes of the throne in reverse, then let the
    # dragon post climb the last fifth. A missing tick on each sixth beat.
    "winding": ("Dm Am Bb F","e - a - D - / E - . . a g / f - d bb - a / f - - . . ."),
    "sextant": ("C Gm F Am","e g c e - g / bb - a g d - / f a c f - a / e - . c - ."),
    "glaze": ("Dm F Gm C","D - - a - f / c - a . . f / bb - d g a bb / c - - g - e"),
    "answering": ("Bb C Am Dm","d - f - - bb / g - e c - g / a - - e - a / D - - - . ."),
    "claws": ("Dm Bb Gm Am","D . a e . e / d f bb d f . / d . g bb . g / a - e . a ."),
    "eclipse": ("Gm F C Dm","bb - . g a bb / a f . c - . / e g . e g c / D a . D . a"),
    "counter": ("Dm C Gm Dm","e a D . e a / E . D c g . / d g a bb . d / f e d d - ."),
    # For rowing to. One pull and a glide, and nobody's in a hurry.
    # Twelve rings and a spoon to steer with. The tune goes up whenever you do.
    "liftoff": ("G C D G","d g b - g b / E - D c - a / a d f# - a D / b - g - . ."),
    "steamring": ("Em C G D","e - b g - b / E - c - a - / D b g - b - / a - f# d - ."),
    "overthespout": ("C G Am D","G - E c - E / D - b g - - / E - c a - c / D - - a - ."),
    "sixsheep": ("F C Bb F","f - f a - a / g - g e - - / d - f bb - a / f - - c - ."),
    "seventhsheep": ("Dm Bb Gm C","a - a f - f / D - bb f - - / g . bb D - bb / c - - . g ."),
    "backyougo": ("Bb F Gm C","D - bb f - bb / C - a f - - / bb a g - . d / e - g c - ."),
    "fivemore": ("C Am F G","g . E - c - / e . c - a - / f - a - c . / b - g - - ."),
    "taptheline": ("F C Dm G","a - a - c - / g - E - c - / f - a - D - / b . D - g ."),
    "stillplaying": ("Am F C G","E - c - a - / c - a - f - / e - g - c - / d - g - - ."),
    "polishedfloor": ("Dm Bb F A","d - - f - - / D - - bb - - / c - - a - f / e - - c# - ."),
    "sixpegs": ("Gm Dm Bb A","bb - - g - - / a - - f - - / d - f - bb - / a - - c# - ."),
    "comein": ("Em C D Bm","e . e . b - / E . c . g - / D . a . f# - / b . d . f# ."),
    "atonce": ("Am Em C Bm","E - - D c - / b - - g e - / c - E - g - / f# - - d - ."),
    "goodbyehello": ("F C C F","f - a - c - / g - e - c - / c - e - g - / c - a - f ."),
    "backagain": ("F Dm Dm F","c . a c f - / a . f a d - / d - a f . a / f - c a . c"),
    "nottoday": ("Bb F C F","d - bb - f - / a - c - f - / e - g - c - / f - - a - ."),
    "sixlights": ("Am F Dm A","e - - c - a / c - - a - f / d - - f - a / e - - c# - ."),
    "andonemore": ("F C Dm Am","a - c - f - / g - - e - c / f - d - a - / e - - c - ."),
    "onetwothree": ("Dm A A Dm","d - f a - a / c# - e a - a / e - g a - a / d - f d - ."),
    "maywe": ("Gm Dm A Dm","bb - a g - - / a - f d - - / c# - e g - e / f - e d - ."),
    "itemone": ("F C Dm C","f . a . c . / g - e . c . / d . f . a . / g - - . . ."),
    "itemtwo": ("Bb F C F","d . f . b . / a - f . c . / e . g . c . / f - - . . ."),
    "onelamp": ("Am F C G","a - . e - . / f - . c - . / e - . g - . / d - - . . ."),
    "anotherlamp": ("F G Am Em","a - . c - . / b - . d - . / c - b a - . / e - - . . ."),
    "sitverystill": ("C F C G","e - g . . . / a - . c . . / g . e - . . / d - - . . ."),
    "lookatthat": ("Am F G C","c e a . e c / a c f . . . / b d g . f d / c - - . . ."),
    "pencilsharp": ("F C G C","a . g f . . / g . e c . . / d g b . a g / e - - . . ."),
    "roundwego": ("D G A D","d f# a - d . / b - g . b d / c# - a . e . / f# - d - . ."),
    "overthetop": ("G D Em A","g b d - . b / a - f# d . . / e g b - g e / c# - a - . ."),
    "mindthegoose": ("Bm G D A","b . d . f# . / g - . d b . / a - f# . d . / e - - . . ."),
    "foldednicely": ("F Dm Bb C","f . a . c . / d - . f . . / d . Bb . f . / e - - . . ."),
    "youcantfold": ("Dm Gm C F","a . f . d . / Bb . g . d . / c . e . g . / f - - . . ."),
    "stormriders": ("Dm Bb Gm A","d . a - - f / d . bb - - f / g . d - - bb / a - - e - ."),
    "holdsteady": ("Dm C Bb A","a . f d - . / g . e c - . / f . d bb - . / a - c# e - ."),
    # The two scores in the loft use the same three notes as the stops.
    # D5 D4 A4 to open the way home, D4 D5 D4 in the passage behind.
    # A bell, two steps up the stair and one long breath. Leave room for the fire.
    # Same four notes on the old sign and in the new answer. Leave the
    # last two beats open each time the lamp changes hands.
    "lamplow": ("Dm F C Bb", "a - d f . . / a - c a g . / e - c e . . / f - d c - ."),
    "bywater": ("Gm Dm Bb Am", "d - g a . . / d - f e d . / d f a bb - a / e - - . . ."),
    "sixdoors": ("F Bb C F", "a - f a . . / d - f bb a . / g e c g . e / f - - . . ."),
    # The same three steps, twice. The third note disappears when
    # the clockwork walkers stop to peer over the rail.
    # A rocking bed song. The last two notes when the shutter opens
    # are the beginning of the porter's tune, twice as far apart.
    # Two parts of one tune. Dot holds two beats longer each time
    # across the boards. In the drill the Hare starts on the upbeat.
    # A hand reaches across the bench on each third beat. The high
    # echo of the clock answers with three quick steps and a thump.
    # Three strokes of the weigher's pencil. In the high room the
    # seventh keeps hanging. At tea the phrase settles in C with a
    # fourth answer above the three. There's a chair to spare.
    # Listen for a C rising a fourth then falling a semitone. The
    # theater plays it with the first pulse missing. When the lamps
    # come on the first note belongs to the little reed upstairs.
    # The drop on the pane falls in thirds. The same figure, climbing,
    # starts the tune that plays when the willow cuttings take.
    "panedrop": ("F C Am Em", "a f . c - . / g e . c . g / e c . a - c / b g . e - ."),
    "dewline": ("Dm G C C", "d f a - f d / g . b d - g / e - c g e c / g - - . . ."),
    # A strut on the lid of a tin. Two claw taps answer the march.
    "coatbuttons": ("G D Em C", "d . g b a g / f# a . d - . / g b e . g b / C - b g . ."),
    "slipjig": ("C G Am D", "e g C . g e / d g . b a g / a . c e a C / A . F# D - ."),
    "sitinfront": ("Em C D G", "b . e g . b / C g e . . g / a - d f# a . / g - - . . ."),
    # The two lights stay one above the other. The lower voice keeps
    # rowing while the reed crosses it, then the crew sing together.
    # The two shifts share the same five notes. Leave the last beat
    # unstruck in the garden, even in the answering phrase.
    "sandstep": ("Dm C Am Dm", "d a . f e d / g e . d c . / e a . c b a / f e d . a ."),
    "pushcart": ("F G Em Am", "c c a . f a / g b d . b a / b g b . e g / a . c b a -"),
    "twoshifts": ("Am Em F Dm", "a - c b a . / g - e . b . / f a c . a . / f - e d - ."),
    "offhour": ("Dm C Am Dm", "d - a f e . / g - e d c . / e a . c b . / f e d - - ."),
    # Two knocks. The rails go up, the second half works its way down.
    # The launch makes the unanswered notes into a long rowing stroke.
    # The near foot on one and the answer on four. The sentries
    # shorten the rest before the second foot. It returns at the stone.
    "hollows": ("Dm Am C G", "d - a . f . / e . c . a - / c - g e . c / g . d b - ."),
    "wetmoss": ("G Am Em D", "g . b d . b / e - c e - . / e g b . g e / a - d . f -"),
    "flint": ("Em D Em Am", "b e . b e . / a d f . d . / b e . g b e / a c e a . ."),
    "yew": ("C Em G D", "e g . c d e / b . e b g e / g d g . b . / a f . d a d"),
    "catchup": ("C G Am Em", "g - e . c - / d . b g . d / e - a . c e / b . g e - ."),
    "waitforme": ("Am D G C", "a . b c - e / a . f d . f / g b . d b g / e - c . . ."),
    "postknock": ("Em Am D G", "e e . g b a / a a . b c . / d . f a d . / b a g . d ."),
    "wetrail": ("G D Am Em", "b . d b a g / a a . f e d / e a . e c a / b . g e - ."),
    "oarlock": ("G C Em D", "d - g . a b / c - e d c . / b . e g b . / a - d . f ."),
    "camehome": ("C D G G", "e - g e d c / a . d a f d / b - g . a b / g - d . g -"),
    "paperboats": ("C Am Dm G", "g - e g a . / c . e g a - / d - f a f d / g . b . d ."),
    "overwater": ("Em Am F G", "e g b . a - / c - . e c a / f . a g f e / d g - . d ."),
    "whitepages": ("Dm G F C", "a f . d . f / g . b g d - / c a f - e . / c - - . . ."),
    "armraised": ("Em Dm Em Am", "e e . b g e / d . a . f . / e g b e - . / a . e . c ."),
    "doubles": ("Am G Em Dm", "a c . a c . / g b d . b g / b . e b g . / d f . a f d"),
    "hightongue": ("F Dm G Em", "a . a f . c / d . d a f d / b g d b . g / e - e . . ."),
    "searoom": ("Dm F C G", "d - a d f . / c . a - f c / e g . e c . / d - g a b ."),
    "headway": ("C Em Am G", "C - a g e g / b . g - e b / a e c . e a / g - . d g ."),
    # The first hand pulls twice. Wait for the other to answer.
    # The tune from the trip back to Saltwake can finish the sentence.
    "twoends": ("C Am Dm G", "e g . . . . / e a . . c - / . . a d f - / b d . g - ."),
    "answerit": ("F C Em Am", ". . a c f . / g e . c e - / b . g e . b / c e - a - ."),
    "shoreward": ("Am Dm G C", "a - e a c e / f a . d f . / g d b - g e / c - - . . ."),
    # The call from Nettle's rope finally lands on the slow, low
    # answer from the Copper Kettle. Leave a whole bar for a late guest.
    # The same three notes pass from the bread knife to the palace
    # and come down the ridge backwards in the dog's quick tread.
    "larkloaf": ("F C Dm Bb", "f a C - . a / g . e g c . / f a C d - . / f d . . c d"),
    "ovenbird": ("F Am Bb F", "f - c . f g / a e . c - . / bb - a g f d / f - - . . ."),
    "shutflue": ("Dm Bb Gm Am", "C - a . f . / d . . . . . / C - a . f d / e . . e - ."),
    "veska": ("Gm Dm Bb Am", "g - d . . g / a - f . d - / bb - - a - d / e - . . . ."),
    # The clacks of the road leave space for the real warning. The lift
    # keeps the first four steps of the runners' round but misses a note.
    # The tune goes up when the bell ought to fall. A little child
    # finishes the phrase on a single repeated note after the hearing.
    "spoon": ("Dm F C Am", "d . f e . a / f - a . c . / e . g . a . / . . a - - ."),
    "tiedrope": ("Dm Am F G", "d a d . e f / a - e . c a / f . a C . c / b . . g - ."),
    "window": ("G Dm Am F", "g . b D . g / a . d . f . / a - c e . a / f a . . C -"),
    "rainward": ("F Am G C", "a . f . c - / e . . e a - / g . D b g . / . . c e g C"),
    "heardhim": ("F G C F", "c - a C . c / g d . b . g / e g . C . C / a - f . f ."),
    # Six coals. First two notes of each answer in the bass. On the
    # rail the second hand arrives late, then catches up in a rush.
    # The slow movement returns to the four notes of the Queen's intake.
    # The relay anticipates the last bell, leaving a place for it to fall.
    "wornkey": ("Dm F Gm Am", "d . a . f . / a c . . f . / g . d . bb . / e . . a - ."),
    "whitebrick": ("Bb F Gm Dm", "d - f . bb d / a . c f . . / bb . g . d g / a . . . . ."),
    "loftlight": ("Gm Dm Bb Am", "d - . . . . / f - e d . . / d . . f - . / e - - . . ."),
    "emptycoat": ("Bb Gm Am Dm", "bb . d . f . / g . . . . d / a - e . . . / d - - . . ."),
    # Heard through the table first. Its falling sixth turns into the
    # little lift on Winnow's last line. Leave the downbeat to the bells.
    "throughlead": ("Dm Bb F Am", "a - . . c . / d - f . d . / c . . a . f / e - - a . ."),
    "underfoot": ("Gm Dm Am Dm", ". . d bb . a / f . a d - . / . e . a - g / f - e d - -"),
    "linenpart": ("C Gm Dm C", ". e . g . e / . d . . bb g / . f . a d . / . e . . . g"),
    "loftpart": ("F Am Gm Dm", ". . a . . f / . . e a - g / . . d g . d / . d . a - ."),
    "knuckles": ("Dm C Bb Am", "d . a d . a / e g . e c . / d . f . bb f / a . e c . e"),
    "secondhand": ("Gm Am Bb Dm", "g d g . d . / a e . a . e / f bb . a f d / . d D . a ."),
    "hotcup": ("F Dm Bb C", "c - f . g a / d . f a . . / f - d . f . / e . . c - ."),
    "heel": ("Bb F C F", "f . d bb . f / a - g f . a / . g e c - . / f - - . . ."),
    "sixcoals": ("Am F Dm G", "a . e . c e / a - . f . c / d . f . a . / g - d . b ."),
    "threehomes": ("F G Am Dm", "c . c f . a / b . . g a b / e . a . e . / d - a f e ."),
    "tongsup": ("Dm Am G F", "d . . a . d / e . . . a e / b g . g d . / c . a c f ."),
    "tongsdown": ("Dm F G Am", "a . d . . . / f . a C c a / d b . g . b / e a . . e ."),
    "floatpea": ("C F Am G", "e g C - . g / f . . c f a / e . c . e a / g b g - d ."),
    "washing": ("F C Dm F", "c . f a - . / e . C g . e / f a . f d . / c . f - - ."),
    "ashlace": ("Am G Dm Am", "e . c - a . / b . g b - . / a . d e . f / e - c a - ."),
    "runner": ("F C Dm Am", "c f a . g f / e c . g e c / f e d a . d / e - c a - ."),
    "coaltail": ("Dm Am Bb C", "d a . e a . / e . a . c a / f d . f bb . / g . e g . c"),
    "forked": ("Am Bb G Am", ". e a C . a / . d f bb . f / . g b D b a / e . c . a a"),
    "pinprick": ("F C Dm Am", "c f a . . . / e - . g e . / f - e d - . / e - - c . ."),
    "blankday": ("Dm G Am Am", "d a . f d . / g - b . a g / e c - a . . / . . a - - ."),
    "redwax": ("Dm C Bb Am", "C a f . d a / e g c g . g / f d f bb . f / a . e g e c"),
    "postdog": ("Dm Gm Bb C", "a . d a . d / g d bb g - d / f . f d . a / g c . e g ."),
    "pearleaf": ("C Am F Em", "e g . . e d / c - a . c e / f - a f . c / b g e - . ."),
    "lateplate": ("F C Dm G", "a . a g f a / g - . e c e / d . f . a . / g - d - b -"),
    "stays": ("F Em G C", "f - c . f a / g e - . b . / . . . . . . / c - - g e c"),
    "nautilus": ("Em Am Dm Em", "b e . g b g / a . c e . a / d f a d . f / e g . b e ."),
    "whipcoil": ("Am G F Em", "c a e . e a / b . d g b . / a c . f a c / b g e . . ."),
    "newtree": ("C F Dm G", "c e . g - . / f a . c . f / d . f a . d / g - b d b g"),
    "cuttings": ("Am F C C", "e . a - e c / f . a c - a / g - e c - e / c - - - . ."),
    "diver": ("Am Dm Em Am", "c - f e - . / d . a - g . / e - b a g e / a - - e . ."),
    "hoodair": ("F Dm Am Em", "a . . f a c / d . f e d . / a - c e - - / b . g e . ."),
    "chainfall": ("Dm Am Em Am", ". c f e d a / . e a c - b / . g b e b g / . a e a c e"),
    "ironjaw": ("Em Dm G Am", "e . g b . g / f . a d e d / g a b D b a / a . e c b a"),
    "countout": ("C F C G", "c . f e - g / a - c f - a / g e c e g - / g - d b - ."),
    "emptyseat": ("Am F Dm C", "e . a c - . / c - a f . a / d f a d f a / g . e c - -"),
    "weigher": ("Dm Dm G Am", "a . a d . f / a . a e . f / b . a g d . / e . c e - ."),
    "underpans": ("F G Dm Am", "c f a c f a / b - d - g . / a f d g f d / e - c b . ."),
    "fourthseat": ("C F Dm G", "g . g c . e / a . a c . f / a f d a f d / g - a b - ."),
    "evenhigher": ("C Am F C", "C - . g e c / C a g e a c / f a C D C a / g - e c - ."),
    "lampskein": ("C Am F G", "e g . e c . / a C . a e . / a g . f e . / d g . a g ."),
    "turnpegs": ("Dm G C Am", "d f a . d . / e g b . D . / C b a - . g / e - c - . ."),
    "squareshoe": ("Am F G C", "a b C . e . / f g a . c . / g a b . d . / e g C . G ."),
    "foxecho": ("Am G F C", "e . a e . c / d . b g . d / f . C a . g / e - - . . ."),
    "wideplank": ("Am C Dm Am", "e . a b c . / g . E . D . / d . f . a g / e - . . . c"),
    "twopoles": ("F C Dm G", "a - C . a c / E - D - c . / d - a - . f / g - - - . ."),
    "hart": ("Dm Am Dm G", "d . a a . d / a . e g e . / d d . f a . / g - d - b ."),
    "hare": ("Am C G Dm", ". b C E C b / a g e . . g / b . D C b . / a . f e d ."),
    "westlight": ("F C Dm Am", "a . c a g . / e . g e . . / d - f a f . / e - . c e ."),
    "roomkettle": ("Gm Dm C F", "g . d . f g / a - f d . . / e . g . c . / f - . . e d"),
    "portertime": ("Dm Am Gm Am", "e - . d - . / c . . e - . / g - . f e . / e - . . . ."),
    "bluecoat": ("Dm F C Dm", "a . f . d . / c - . f g a / g . e . c . / d - . . . ."),
    "mold": ("Dm F Gm Am", "d . a . f e / f . a . c . / d . g . f d / e - . . a ."),
    "tooth": ("Dm C F Am", "a . f . d . / g . e . c . / f . a . . . / e - d . c ."),
    "pause": ("F C Dm Am", "a - g f - . / g - e c - . / f - . . e . / d - . . . ."),
    "plank": ("Am Em F G", "e e a . b . / g . e b . e / a a c . f . / d . b g . d"),
    "otherfoot": ("Am G Dm Em", "a . e c . e / d d b . g . / f . a d . a / e e . b - ."),
    "hookleft": ("Em D C Bm", "e . b . e g / f# . a . f# d / e . c . g e / d . f# b . ."),
    "slipunder": ("Em G Am Bm", "e - g . f# e / b . a . g . / a - e . c e / f# - . d - ."),
    "sixbeds": ("G D Em C", "b - . g a b / a . d f# - . / g - b e - . / g - e c - ."),
    "lastround": ("Em Bm C D", "b - e g . a / b - f# d - . / e g . a - g / f# - a d - ."),
    "offduty": ("G C D G", "b - . g a b / C - . e g . / a . f# d - . / g - - . . ."),
    "thisend": ("D G Bm A", "D - d a - . / b - . g . a / f# a b D - b / a - - . . ."),
    "otherend": ("D Bm G A", "d . D d - . / f# - . a b . / b - a g . d / e - - . . ."),
    "letgo": ("G A Bm D", "g b . D - . / C# . e a - . / b . a f# - e / d - - . . ."),
    "oneelephant": ("F Bb C F","f . . a . . / Bb . . d . . / c . e g . e / f - - . . ."),
    "howfaraway": ("Dm Bb F C","a - . f . . / d - . f . . / c . a . f . / g - - . . ."),
    "warmtoes": ("G Em C D","b - d . g . / e - g . b . / c . e . g - / a - f# - . ."),
    "onlytheevening": ("C G Am D","e . g . c . / d - b . g . / c - e . a . / f# - - . . ."),
    "threebaths": ("G C D G","d . b . g . / e . c . g . / f# . d . a . / g - - . . ."),
    "howmanyfeet": ("D A D G","d f# a d . a / c# e a . . a / d f# a . f# d / b - g . . ."),
    "andonehat": ("G D A D","g b d . b g / f# a d . a f# / e a c# . a e / d - - . . ."),
    "ontiptoe": ("G D C G","d . g . b . / a - f# . d . / e . g . c . / b - - . . ."),
    "andthenup": ("Em C G D","e . g . b . / c - b . g . / b . d . g . / f# - - . . ."),
    "overthefields": ("C G Am D","c - e . g . / b - g . d . / c . b . a . / d - - . . ."),
    "keepstill": ("Dm Gm Dm A","d . . f . . / g . . bb . . / a . f d . . / e . . c# . ."),
    "waselbow": ("Bb F Gm A","d . bb . d . / c . a . c . / bb . g . bb . / a - . . . ."),
    "readyornot": ("C F G C","g - c - e - / f - a - c - / b - d - g - / e - c - - ."),
    "hereicome": ("F C F C","a c f - a - / g - e - c - / a c f - a - / g - c - - ."),
    "allofthem": ("Am F C G","c - a - e - / f - a - c - / e - g - c - / d - b - g ."),
    "somebodyknows": ("Em Am Em Em","e . g . b . / c - a . . . / b . g . e . / e - - . . ."),
    "dontsay": ("Am Em Am Em","a . c . e . / g . e . b . / c . a . e . / e - . . . ."),
    "whatwasi": ("Am F Am F","a - c - - - / f - - - - - / a - c - e - / f - - - - ."),
    "tipoftongue": ("Dm Am F C","d - f - a - / a - - - - - / f - a - c - / g - - - - ."),
    "ohthat": ("F C F C","f a c f - a / g - e c - g / f a c f - a / g - c - - ."),
    "wehadkites": ("Dm Am Bb C","d - f a - f / e - c a - c / d f bb - f d / e - g c - ."),
    "andcake": ("F Bb C F","a - a c - a / bb - bb d - bb / g e c g - e / f - - f - ."),
    "undertherug": ("Dm Dm A Dm","d . d f . a / d . d f - . / c# . e a . e / d - - . - ."),
    "hophophop": ("Gm Dm A A","g . bb d . bb / a . f d - . / e . g bb . g / a . a . a ."),
    "careless": ("C F G C","g - E - c - / a - - E - . / b - D - g - / E - c - - ."),
    "standunder": ("Am F C G","a - c - E - / c - a - f - / e - g - c - / d - b - - ."),
    "nineoutoften": ("F G Em Am","a - - f - a / b - - g - b / g - b - E - / c - - a - ."),
    "bottomup": ("Em D C G","b - E - D - / a - D - - - / g - c - b - / d - g - - ."),
    "slowfish": ("C Am F G","E - - c - - / a - c - E - / f - a - c - / b - - d - ."),
    "lampsbelow": ("G D Em C","b - D - - - / a - f# - - - / g - b - E - / e - g - c ."),
    "hic": ("Dm A Dm Gm","d . a . . D / c# . a . . C# / d . f . a . / g . bb . D ."),
    "souponthestove": ("Bb F Gm A","bb - - D - - / a - - c - - / g - bb - D - / c# - - a - ."),
    "warmcup": ("D G D A","f# - a D - a / b - g d - - / a - f# d - f# / e - - a - ."),
    "hammock": ("G D Em A","b - - d - g / a - - f# - - / g - b e - - / c# - e a - ."),
    "laneup": ("C F C G","g . C D - C / a - C F - - / g . C E - D / D - b g - -"),
    "supperbell": ("Am F C G","E - E D - C / C - a a - - / g . C E - C / D - - g - -"),
    "goathop": ("F C G C","a . C F - C / E - C g - - / D . b g - b / C - - - . ."),
    "rowing": ("F C Dm Bb","f . a C - a / g - e g - - / d . f a - f / d - f bb - -"),
    "overside": ("Dm Am Bb C","a . f d - f / e . g a - - / d - f bb - a / g - - . . ."),
    "tiedup": ("F Bb C F","c - f a - g / f - d f - - / e - g C - g / f - - - . ."),
    # Song of the first bell. The same intervals are played by Pip.
    "bell": ("D G As D", "d - f# D - - / a - D b g - / a - - f# e - / d - - - . ."),
    "dawn": ("D Bm G As", "d - f# D - - / a - f# d - - / g - a b - D / E - - - . ."),
    "answer": ("Bm A G D", "F# - E D - b / C# - - E - - / D - b a g - / a - f# d - -"),
    "sun": ("Em F#m G A", "b - g e - f# / a - C# E - - / G - F# E D b / a - - - . ."),
    "lanes": ("G D Em As", ". . d g - a / f# - e d - - / . e f# b - g / a - - . . ."),
    "loft": ("G Bm A D", "b - a g - a / D - - f# - - / a - b C# - e / f# - - - . ."),
    "child": ("D G D As", "a - f# a - e / d - b g - - / f# a D E - D / a - - - . ."),
    "road": ("Em D G D", "b g e b - a / f# - a D - - / D - b a g e / f# - - d - -"),
    "letter": ("G D G D", "b - g d g a / f# a D a - - / b g a D - b / a - f# d - -"),
    "pace": ("G C D G", "g a b D - E / G - E D c - / d f# a f# E D / b - g g - -"),
    "sails": ("C G Em D", "E - G E D c / d - g b - - / e g b E - D / a - - f# - -"),
    "corn": ("G C D G", "d - g b - D / E - c e - g / a - D a - f# / g - - - . ."),
    "wheel": ("Em G D As", "e - - b - - / D - a b - - / a - - d - f# / e - - - . ."),
    "echo": ("Em Bm G A", "E - D b - g / a - b D - - / g - - b - g / e - - . . ."),
    "rise": ("G A Bm Em", "g - a b D - / E - a C# E - / F# - - D - b / e - - - . ."),
    "rest": ("Bm G Em As", ". . b f# - - / . d g . . . / . . b e - - / . . . . . ."),
    "night": ("Bm Em G F#m", "D - - C# - b / . . g e - - / . . b a - g / f# - - - . ."),
    "star": ("G Bm Em Ds", ". . . b - - / D - - F# - - / E - - b - - / a - - - . ."),
    # Somebody counting, who isn't good at ten. It climbs, gets as far as nine,
    # and has to go back. Only the last line ever lands.
    "nearlyten": ("G Em C D", "g - b D - . / e - g b - . / c - e g a b / a - - . . ."),
    "ninenine": ("G Bm C Ds", "g - b D - . / F# - D b - . / E . E . E . / D - - . . ."),
    "biscuit": ("C G Am D", ". . g E - - / . . b D - - / . . c a - e / f# - - . . ."),
    "ten": ("C D Em G", "E - D c - g / a - b C - D / b - g E - F# / G - - - . ."),
    # Two hammers and a hum. The smith sings, and the mountain takes the low part.
    "anvil": ("Dm C F Am","d - a d . a / c - g e - - / f . a c . a / e - - . . ."),
    "lowbit": ("Dm Gm F Am","D - - a - f / d - g bb - - / a - f c - - / e - - - . ."),
    "extra": ("F C Bb F","a - f c d f / g - e c - - / d f bb a g f / f - - - . ."),
    "digdig": ("Dm Dm Bb Am","d . d a . a / d . d f . d / bb . f d . f / e . e a . ."),
    "nobodysaid": ("Gm Dm Bb Am","g - - bb - a / f - d - - - / . . d f - g / a - - e - -"),
    # The bell's three notes again, slowed down until they are a lullaby.
    "lullow": ("D Bm G A","D - - - f# - / b - f# - - - / g - b - d - / c# - - - a -"),
    "gran": ("G D Em A","b - - g d - / a - - f# - - / g - b a g - / e - - - - -"),
    "tiptoe": ("Bm Em G F#m","b . . d . . / e . g . . e / d . . b . g / f# . - . . ."),
    # In, and out, and a gull that wants the last word.
    "shells": ("D G A D","a - - f# - - / b - D - b - / a - - C# - - / D - - - . ."),
    "pebbles": ("G Em A Bm",". d g b g d / e - g b - - / C# - a e - a / b - - f# - -"),
    "cobbles": ("Dm Bb F C", "d f a - g f / d - f - . . / c f a - g - / e - g - . ."),
    "litwindow": ("Bb F Gm A", "D - . a - . / f - a - . . / g - bb a - g / e - - - . ."),
    "onemorehour": ("Dm Dm Gm Dm", "d - - d e f / d - - . . . / g - f e - f / d - - - . ."),
    "dongdong": ("Dm Am Dm A", "d - d - a - / e - e - . . / d - f - a - / c# - e - . ."),
    # Everybody sitting down, and then nobody needing to say anything.
    # Everybody comes in at once, and it's the first tune anybody learned, grown up.
    "everybody": ("D G A D","d - a - D - / b - a - g - / a - C# - E - / D - a - f# -"),
    "allofus": ("Bm G D A","f# a b D b a / g b D - b - / a f# a D - a / C# - b a e -"),
    "onceagain": ("G D Em A","D - b g b D / a - f# d f# a / b - g e g b / a - - C# - ."),
    "bigfinish": ("G A Bm D","g b D b D g / a C# E - C# a / b D F# - D b / D - - - - ."),
    # Leaves. They come down whenever they like, so it does as well.
    "leafone": ("Am F C G","E - . c - a / . f a - c - / g - e - . c / d - b - - ."),
    "leaftwo": ("F G Em Am",". a - c - f / g - . d - b / e - g - b - / a - - . e ."),
    "bonfire": ("C Em F G","e g c - g - / b - g - e - / f a c - a f / g - - d - ."),
    # Three notes going up, because that's what everything's doing.
    "budding": ("G C D G","d g b - g - / e g c - - e / f# a D - a - / b - g - - ."),
    "opening": ("Em C G D","b - g e g b / c - e g - e / d g b D - b / a - f# - - ."),
    "beesagain": ("C G Am D","E D c - g - / D b g - d - / c a e - a c / d f# a D - ."),
    "roundtable": ("G C Am D", "d - g - b - / c - e - g . / a - c - e - / d - f# a - ."),
    "movealong": ("Em C G D", "g . b g . e / e - g c - . / d - g - b - / a - f# d . ."),
    "borrowed": ("Bm G D A", "f# - - d - - / g - - b - - / a - - f# - - / e - - - . ."),
    "getup": ("D G A D", "d - f# - a - / b - D - b - / C# - a - e - / D - - - . ."),
    "badweek": ("Em Am Em Bm", "e - - b - - / a - - c - e / g - f# - e - / b - - - . ."),
    "newyear": ("D A G D", "a - D - C# b / a - C# - e - / b - D - g b / a - f# - d -"),
    "smallchair": ("D Bm G D","f# - a - - - / f# - b - - - / g - b a g f# / d - - . . ."),
    "vanity": ("Em C Am Bm","e . g . b - / c . e . g - / a . c . E - / d - f# - . ."),
    "inn": ("D A G D", "a - d f# - a / C# - b a - e / d e g b - g / a - f# d - -"),
    "kettle": ("Em A Bm D", "g e f# g - b / C# a e a - C# / D - b f# - d / a - - - . ."),
    "home": ("D G Em D", "f# a D a - - / g - b d e g / b - a g - e / f# - - d - -"),
    "hush": ("Dm Bb Cs Dm", "d - - . . . / . . . a - - / g - - . c - / d - - - . ."),
    "cradle": ("Gm Dm Bb Am", "d - - g - - / . . D f - - / . . . d - f / e - - - . ."),
    "lost": ("Dm F Gm As", ". . . a - - / c - - f - g / d - - . . . / . . . e - -"),
    "cold": ("Dm Gm Am Dm", ". a - . . . / g - d . . f / e - - a - - / d - - - . ."),
    "debt": ("Em C Am Ds", "e - . b - . / c - . E - . / a - b c - e / d - - - . ."),
    "iron": ("Em G C Bm", ". . . g - - / b - . D - - / E - - e - - / . . . b - -"),
    "glass": ("C D Em Em", "E D c . . . / D a f# . . . / e g b E - D / b - - - . ."),
    "chase": ("Bm G Em F#m", "b . b D - C# / b g . g - d / e . b g - e / f# - a f# - ."),
    "tread": ("Bm Em G F#m", "f# f# . f# a b / E - b g . e / D - b g d g / f# - . a - ."),
    # A palace drum and a wooden bird imitate one another.
    "windup": ("G D Em G", "d . g b g . / d . f# a - f# / e g b E b g / d . g b - ."),
    "vanes": ("C G Bm D", "E D c g c e / d - b g . a / b . D F# D b / a - a D - -"),
    "clatter": ("Em Am D G", "g e . b e g / a . e a c . / f# e d a f# D / g b g . b ."),
    "gears": ("C Am D G", "E - g c e g / a . c E - c / D . a f# a d / g - - . . ."),
    "guard": ("Dm Bb Gm Am", "d . d a . a / f - . D - . / d . g d . g / a - e c - ."),
    "wave": ("Dm C Bb As", "a - f D . d / g - e c . e / f g f d . f / e - - a - -"),
    "antlers": ("G D Em C", "g b g D - b / a d f# a D E / b g b E - g / c - - g - e"),
    # Rime's post call opens out in sixths, then climbs to the high A
    # just as the harp drops away. The return starts with Pip's chime.
    "soar": ("G D As Bm", "d - b - a g / f# - D - - a / e - D C# - a / b - - - . ."),
    "high": ("G Bm C D", "g - b D - - / F# - E D - b / c - g E - D / F# - - A - -"),
    "thermal": ("Em D C G", "E - - E D b / a - d f# - a / E - D c - g / b - - . . ."),
    "slowboat": ("G C Am G", "g - b - d - / e - d - b - / a b - D - c / b - a - g ."),
    "fastboat": ("G C D G", "g b d b g b / e g e d b d / a c a f# d f# / b g a f# g ."),
    "posthorn": ("D G Bm As", "d - f# D - - / b - D E D b / F# - - D - b / a - - . . ."),
    # The wick answers itself an octave up. Hear the same five
    # opening pitches skip through the faster downhill reel.
    "wood": ("Bm Em A D", "f# - . b D - / E - b . . g / a - . e f# g / f# - - d - -"),
    "door": ("G D Em Bm", ". b a g - - / . a f# e d - / e - b - E D / b - - f# - ."),
    "moth": ("Em F#m G D", "g - . b - g / a - . C# - a / b - a b g e / f# - - . . ."),
    "fox": ("Bm G Em F#m", "b - g f# - . / d - . g - . / b - D b g - / f# - - . . ."),
    # The two sisters used to have a speaking tube between their pillows.
    # One phrase is a question. The second changes only the last two notes.
    "receiver": ("Em G D C", "b - b . E - / . D b g - b / a - e f# - . / . g e d - ."),
    "cup": ("Em G D C", ". b b . E - / . D b g - b / a - e f# - . / . g e D E -"),
    "tangle": ("Am C D Em", "a - e c - . / e . g b g . / a - D a f# . / b - - - . ."),
    "leaf": ("Bm Em A D", "f# b D E - b / g e . b g e / a e f# g a C# / D - a f# d ."),
    "spin": ("G Em D A", "d g a b - g / b g e g - e / a f# d a D a / C# - a . e a"),
    "race": ("Bm F#m G A", "D b f# d f# b / C# a f# e f# a / b - a g b D / E - C# a - e"),
    # Brock knits in the first line. In the last, a far lamp answers.
    "vigil": ("G Em C D", "d - - g - a / b - g e - - / c - e g - e / d - - - . ."),
    "needles": ("Em Bm C G", "e - g b - a / f# - d b - - / c - e g - a / b - - g - -"),
    "ninth": ("Am C G D", "a - c E - c / g - e c - - / b - D g - b / a - - - . ."),
    # Sedge rocks like a moored boat, two beats and a wait. The last phrase is
    # Tansy's cup tune, a step higher, heard from across the water.
    "mooring": ("D A Bm G", "f# - a d - . / e - c# a - . / d - f# b - a / g - - d - ."),
    "tide": ("G D Em A", "b - - a g - / f# - a d - - / g - e b - g / a - - - . ."),
    "farcup": ("Em A D G", ". c# c# . f# - / . E c# a - c# / b - f# a - . / . a f# e d -"),
    # The River Warden's part is the low one. Five window bells come down over
    # it, and the last bar always waits as long as one slow breath.
    "breathing": ("Dm Bb Gm Dm", "D - a - - - / bb - - a - - / g - bb - a - / d - - - . ."),
    "windows": ("F C Dm Bb", "a - g - f - / g - e - c - / f - a - D - / bb - - - . ."),
    "floor": ("Dm Am Bb C", "d - - d - f / e - - - . . / d - - f - g / c - - - . ."),
    # Two notes and a wait, like something heavy taking a step. The bell tune
    # is in there too, upside down.
    "undertow": ("Dm Dm Bb Am", "d - - . . . / a - d - . . / f - e - d - / e - . . . ."),
    "emptyhelm": ("Gm Dm As Dm", "bb - a - g - / f - . . d - / e - g - bb - / a - - - . ."),
    # Three steps and a look behind you. The hedge comes in underneath, slowly,
    # and in the last bar it sits down.
    "bramble": ("Em C Am Bm", "e . g . b . / c - . g . . / a . c . e . / f# - . . . ."),
    "oldhedge": ("Am Em C D", "a - - g - e / g - - e - . / e - g - c - / a - - . . ."),
    # Seven spoons in a bush, a light that hiccups twice, and a tune whistled
    # flat by somebody very tall.
    "spoons": ("Em G Am Bm", "e . b e . b / g . b D - . / a . e a . c / b - f# - . ."),
    "farlight": ("C G Am Em", "g - . g - . / D - - b - . / c - . c - . / e - - - . ."),
    "strawhat": ("G Em C D", "b - D b g - / e - g b - . / c - b a g - / a - f# d - ."),
    # The order from the Watch, still going round. Nobody ever answered it here.
    "lastorder": ("Dm Gm Bb Am", "D - a - e - / d - - . . . / . . f - e - / e - - - . ."),
    # Boots in deep snow, and a bell a long way down the mountain.
    "crunch": ("Em C G D", "e - g b - . / c - e g - . / b - a g - d / f# - - - . ."),
    "farbell": ("G D Am Em", "D - - b - - / a - - f# - - / c - E - D - / b - - - . ."),
    "breathcloud": ("C G Am D", ". e g E - - / . d g b - - / . c e a - g / f# - - d - ."),
    # Salt on the wind. Every line goes out, waits, and comes in again.
    "saltwind": ("Dm C Bb F", "d - a - g f / e - g - . . / f - bb - a g / a - - f - ."),
    "gullstep": ("F C Gm Dm", "c f a c f a / g - e c - . / bb a g d g bb / a - - - . ."),
    # Somewhere past the last fence, with nobody to tell you to come back.
    "lastfence": ("G Em C D", "d g b - a g / e g b - - . / c e g E D c / a - - f# - ."),
    "openmap": ("D A G D", "f# - a D - - / E - C# a - - / b - D g - b / a - f# d - ."),
    "whistlinghill": ("Bm G D A", "b . D b f# . / g . b g d . / f# - a D - f# / e - - - . ."),
    # Rain on a tin roof. The gaps are where you listen for it.
    "tinroof": ("Am F C G", "a . a . E . / a . f . c . / g . g . e . / d - - b . ."),
    "puddle": ("C G F G", "e g . e g . / d g . b - . / a . f a . c / b - g d - ."),
    "drainpipe": ("F C Dm G", "f - a c - . / g - e c - . / d f a D a f / g - - - . ."),
    # The first morning, before anybody's trodden on it.
    "nobodyup": ("D G Bm A", "f# . . a . . / g . . D . . / f# . . b . . / a - - C# - -"),
    "snowball": ("G D C D", "g b D b g b / a f# d f# a . / c e g c - e / f# a D - . ."),
    "mittens": ("D Bm Em A", "a - a f# - d / b - b f# - . / g - b E - b / C# - a e - ."),
    # On the toes. Stop. Did anybody hear that?
    "shush": ("Em Em Am Bm", "e . f# g . . / . . e . . . / a . b c . . / . . f# . . ."),
    "bigfeet": ("Em G Am Bm", "e - . . b . / g - . . d . / a - . c . e / f# . f# . . ."),
    # Eight cousins, five instruments, and one of those is a bucket.
    "bucketband": ("G C D G", "g . d g . b / c . g E . c / a f# d a f# D / b . g d . ."),
    "washingline": ("C G D Em", "E D c g - c / b - d g b - / a . f# D . a / g - e b - ."),
    "maslaugh": ("G G C D", "D . D b g . / D . D b g . / E D c b a g / f# - a d - ."),
    # Very old gold, and somebody very small keeping it clean.
    "goldlamp": ("D A Bm F#m", "D - f# a - f# / C# - e a - - / b - D f# - b / a - - C# - -"),
    "ninestands": ("G A D Bm", "b - - D - b / C# - - E - a / F# - D a - f# / b - - - . ."),
    "featherduster": ("Em A D G", "g . b g . e / a . C# a . e / f# a D f# a D / b - g - . ."),
    # A room that you chose the curtains for.
    "curtains": ("G Em Am D", "b - g d - g / b - e g - . / c - a e - a / f# - - a - ."),
    "secondcup": ("C G Am G", "e - g c - . / d - g b - . / c - b a - e / g - - - . ."),
    "loftwindow": ("D G A D", ". . a D - a / . . b D - b / . . C# E - C# / D - - - . ."),
    # Knock, knock. Come in, mind the cat, sit down, have one of these.
    "knockknock": ("D G D A", "d . d a - . / g . g b - . / f# a D a f# a / e - - C# - ."),
    "havebiscuit": ("G D Em A", "b a g b a g / a - f# d - . / e g b e g b / C# - a - . ."),
    "mindthecat": ("Bm Em A D", "f# . b f# . b / g - e b - . / a . e C# . a / D - f# - . ."),
    # Three towns up a tree, under a hill and beside a very long street.
    "upthestairs": ("F Bb C F", "c f a c f a / d f bb D - . / c e g E - g / f - a - . ."),
    "steamykettle": ("Bb F Gm C", "D - bb f - . / c - a f - . / bb - g d - g / e - g c - ."),
    "lostslipper": ("Dm Gm C F", "a . f d - . / bb . g d - . / g . e c - e / f - - - . ."),
    # Chalk, ink, and the last ten minutes before home.
    "chalkdust": ("C F G C", "c d e g - e / f g a c - a / b a g d - g / e - c - . ."),
    "hometime": ("G C D G", "b b . D - b / c c . E - c / a a . D - F# / G - - - . ."),
    # Something enormous, asleep, and you're sitting on it.
    "bigsleep": ("D D G D", "d - - - - - / a - - f# - - / g - - b - - / a - - - . ."),
    "turnover": ("Bm G Em A", "b - - f# - - / d - - g - - / e - - b - - / a - - - . ."),
    # One lens, and a very great deal of sky.
    "longglass": ("Em D C Bm", "b - E - - g / a - F# - - d / g - E - - c / f# - D - - ."),
    "countingstars": ("C D Em G", "g c E g c E / a d F# - - . / b e G - - . / D - b - . ."),
    # Water in the dark, going plink. It thinks that it's a piano.
    "plink": ("Am Em F C", "E . . a . . / b . . g . . / c . . a . . / g . . e - -"),
    "greenlight": ("F Am Dm G", "a - c - f - / e - a - - . / d - f - a - / g - - b - ."),
    "homefire": ("G D Em Bm", "b a g d . g / a f# d D - a / g e g b g e / b - f# b - ."),
    "run": ("C G D G", "c e g E D c / g b d g - b / D f# a D - E / g - b g - -"),
}

# A, A', bridge, return. An underscore lets the accompaniment carry a verse.
pieces = [
    ("TITLE", 144, "harp", "reed", "bell dawn answer bell _rest sun answer bell"),
    ("FIELDS", 161, "lute", "reed", "lanes loft _child road bell _lanes child road"),
    ("ORCHARD", 186, "lute", "dulcimer", "letter pace sails corn _letter pace _sails corn"),
    ("FALLS", 141, "harp", "dulcimer", "wheel _echo rise wheel echo _rise iron glass"),
    ("NIGHT", 109, "harp", "reed", "night _rest star _night rest _night star rest"),
    ("HEARTH", 169, "lute", "reed", "inn kettle inn home _lanes kettle _inn home"),
    ("HUSH", 96, "harp", "mallet", "hush _cradle lost cold _hush cradle _lost cold"),
    ("CLOCK", 133, "dulcimer", "mallet", "iron debt _glass debt glass _iron rise glass"),
    ("CHASE", 260, "lute", "viol", "chase tread chase _tread tread chase sun tread"),
    ("BOSS", 231, "lute", "viol", "guard wave _guard wave guard lost guard wave"),
    ("PARADE", 226, "lute", "mallet", "windup vanes clatter gears _windup clatter vanes gears"),
    ("FLIGHT", 181, "harp", "reed", "soar high thermal _posthorn _soar posthorn high thermal"),
    ("WICK", 136, "harp", "mallet", "wood door _moth fox _wood moth door fox"),
    ("BRANCHES", 243, "lute", "reed", "leaf spin _race homefire leaf race spin homefire"),
    ("WATCH", 118, "harp", "reed", "decree shadows _decree petition guest _shadows petition guest"),
    ("SKYWORKS", 132, "harp", "mallet", "winding sextant _glaze answering _winding glaze guest answering"),
    ("EXCHANGE", 127, "harp", "reed", "receiver cup _door tangle decree _tangle receiver cup"),
    ("HOLD", 118, "harp", "reed", "vigil needles _vigil ninth needles _ninth vigil needles"),
    ("MARCH", 124, "lute", "reed", "mooring tide _mooring farcup tide _farcup mooring farcup"),
    ("CHOIR", 104, "harp", "reed", "breathing windows _floor windows floor _breathing windows floor"),
    ("CRYPT", 92, "reed", "harp", "undertow _emptyhelm undertow emptyhelm _undertow emptyhelm"),
    ("BRIAR", 126, "lute", "reed", "bramble _oldhedge bramble shadows _oldhedge bramble _shadows oldhedge"),
    ("THORNWILD", 114, "lute", "reed", "spoons _farlight spoons strawhat _farlight spoons _moth strawhat"),
    ("COURT", 88, "harp", "viol", "lastorder _decree lastorder guest _lastorder decree _guest lastorder"),
    ("INN", 152, "lute", "reed", "slowboat fastboat _slowboat homefire fastboat _guest slowboat fastboat"),
    ("EMBER", 138, "dulcimer", "reed", "anvil lowbit _anvil extra lowbit _extra anvil lowbit"),
    ("WORKINGS", 116, "dulcimer", "viol", "digdig _nobodysaid digdig shadows nobodysaid _digdig nobodysaid digdig"),
    ("DEEP", 72, "harp", "reed", "bell _lullow bell gran _bell lullow gran bell"),
    ("DIM", 104, "mallet", "viol", "shadows _tiptoe tiptoe shadows _lullow tiptoe _shadows tiptoe"),
    ("COAST", 112, "harp", "reed", "shells _pebbles shells smallchair _tide pebbles _shells smallchair"),
    ("LOOKING", 108, "mallet", "viol", "vanity _tiptoe vanity shadows _vanity tiptoe vanity _shadows"),
    ("CITY", 94, "harp", "reed", "cobbles _litwindow cobbles onemorehour _cobbles litwindow _onemorehour cobbles"),
    ("VOICE", 80, "harp", "viol", "onemorehour _onemorehour decree onemorehour _lastorder onemorehour _decree onemorehour"),
    ("ARMORY", 112, "mallet", "viol", "dongdong _tiptoe dongdong emptyhelm _dongdong tiptoe dongdong _emptyhelm"),
    ("ROUND", 98, "harp", "reed", "roundtable _movealong roundtable smallchair _roundtable movealong _smallchair roundtable"),
    ("KING", 76, "harp", "viol", "borrowed _borrowed getup borrowed _smallchair borrowed getup _getup"),
    ("WINTER", 100, "mallet", "viol", "badweek _shadows badweek tiptoe _badweek shadows badweek _tiptoe"),
    ("DAWN", 118, "harp", "reed", "newyear _getup newyear roundtable _newyear smallchair newyear _getup"),
    ("FAIR", 161, "lute", "reed", "hawker towboat _hawker twolights penny _towboat twolights penny"),
    ("ECLIPSE", 224, "dulcimer", "viol", "claws eclipse claws counter _eclipse decree counter answering"),
    ("POST", 237, "lute", "reed", "antlers run _sails corn pace _run antlers corn"),
    ("PASS", 122, "harp", "reed", "crunch _breathcloud farbell crunch _farbell breathcloud _crunch farbell"),
    ("SALT", 134, "lute", "reed", "saltwind _gullstep saltwind mooring gullstep _saltwind _mooring gullstep"),
    ("WILD", 158, "lute", "reed", "lastfence openmap _whistlinghill lastfence bell _openmap whistlinghill openmap"),
    ("RAIN", 128, "dulcimer", "mallet", "tinroof puddle _tinroof drainpipe puddle _drainpipe tinroof drainpipe"),
    ("SNOWDAY", 164, "mallet", "dulcimer", "nobodyup snowball mittens _nobodyup snowball mittens _snowball nobodyup"),
    ("TIPTOE", 116, "lute", "mallet", "shush _bigfeet shush bigfeet _shush _bigfeet shush bigfeet"),
    ("GULLY", 192, "lute", "reed", "bucketband washingline maslaugh _bucketband washingline maslaugh _washingline bucketband"),
    ("TREASURE", 126, "harp", "dulcimer", "goldlamp ninestands _featherduster featherduster goldlamp _ninestands ninestands goldlamp"),
    ("COTTAGE", 140, "lute", "dulcimer", "curtains secondcup _curtains loftwindow home _secondcup curtains loftwindow"),
    ("NEIGHBOR", 172, "lute", "reed", "knockknock havebiscuit mindthecat _knockknock havebiscuit _mindthecat mindthecat knockknock"),
    ("VISITS", 156, "dulcimer", "reed", "upthestairs steamykettle _lostslipper upthestairs lostslipper _steamykettle steamykettle upthestairs"),
    ("SCHOOL", 176, "lute", "mallet", "chalkdust hometime _chalkdust child hometime _hometime chalkdust hometime"),
    ("PILLOW", 66, "harp", "reed", "bigsleep _turnover lullow bigsleep turnover _lullow _bigsleep turnover"),
    ("STARS", 104, "harp", "mallet", "longglass countingstars _longglass star countingstars _countingstars longglass countingstars"),
    ("CAVES", 98, "harp", "mallet", "plink _greenlight plink pebbles greenlight _plink _greenlight plink"),
    ("ISLES", 88, "harp", "bell", "nearlyten biscuit _nearlyten ninenine biscuit _ninenine nearlyten ten"),
    ("CONCERT", 148, "reed", "harp", "everybody allofus _everybody onceagain allofus _onceagain bigfinish everybody"),
    ("FALLING", 178, "viol", "lute", "leafone bonfire _leafone leaftwo leafone _bonfire leaftwo leafone"),
    ("OSIER", 132, "reed", "harp", "rowing overside _rowing tiedup overside _overside rowing tiedup"),
    ("TEAPOT", 168, "dulcimer", "mallet", "liftoff steamring _liftoff overthespout liftoff _steamring overthespout liftoff"),
    ("HALFWAY", 112, "reed", "harp", "sixsheep backyougo _sixsheep seventhsheep sixsheep _backyougo seventhsheep sixsheep"),
    ("KETTLE", 122, "harp", "dulcimer", "warmcup hammock _warmcup hammock warmcup _hammock _warmcup warmcup"),
    ("DRIPS", 126, "dulcimer", "harp", "careless standunder _careless nineoutoften careless _standunder nineoutoften careless"),
    ("UPSIDE", 92, "harp", "bell", "bottomup slowfish _bottomup lampsbelow bottomup _slowfish lampsbelow bottomup"),
    ("HICCUPS", 172, "viol", "reed", "hic souponthestove _hic hic souponthestove _hic _souponthestove hic"),
    ("PLAYTIME", 164, "mallet", "harp", "fivemore taptheline _fivemore stillplaying fivemore _taptheline stillplaying fivemore"),
    ("INDOORS", 96, "dulcimer", "bell", "polishedfloor sixpegs _polishedfloor polishedfloor sixpegs _polishedfloor _sixpegs polishedfloor"),
    ("COMEIN", 176, "viol", "reed", "comein atonce _comein comein atonce _comein _atonce comein"),
    ("BACKWARD", 138, "reed", "mallet", "goodbyehello backagain _goodbyehello nottoday goodbyehello _backagain nottoday goodbyehello"),
    ("LANTERNS", 92, "harp", "bell", "sixlights andonemore _sixlights sixlights andonemore _sixlights _andonemore sixlights"),
    ("ONETWOTHREE", 172, "viol", "dulcimer", "onetwothree maywe _onetwothree onetwothree maywe _onetwothree _maywe onetwothree"),
    ("FORGOTTEN", 76, "harp", "bell", "whatwasi tipoftongue _whatwasi whatwasi _tipoftongue whatwasi _whatwasi tipoftongue"),
    ("REMEMBERED", 148, "reed", "mallet", "ohthat wehadkites _ohthat andcake ohthat _wehadkites andcake ohthat"),
    ("BUNNYHOP", 164, "bass", "mallet", "undertherug hophophop _undertherug undertherug hophophop _undertherug _hophophop undertherug"),
    ("FASTONES", 84, "reed", "harp", "itemone itemtwo itemone itemtwo _itemone itemtwo"),
    ("ROUNDWEGO", 138, "reed", "harp", "roundwego overthetop _roundwego mindthegoose roundwego overthetop _mindthegoose roundwego"),
    ("FOLDED", 84, "mallet", "reed", "foldednicely youcantfold _foldednicely youcantfold foldednicely _youcantfold"),
    ("CROSS", 144, "viol", "bass", "stormriders holdsteady _stormriders stormriders holdsteady _holdsteady stormriders holdsteady"),
    ("HANDS", 78, "viol", "harp", "lamplow bywater _lamplow lamplow bywater _bywater lamplow sixdoors"),
    ("SNAPLOCK", 138, "mallet", "bass", "hookleft slipunder hookleft _hookleft slipunder hookleft _slipunder slipunder"),
    ("WEIGHER", 99, "mallet", "viol", "weigher _weigher underpans _underpans weigher underpans"),
    ("FOURTHSEAT", 85, "harp", "reed", "fourthseat evenhigher _fourthseat fourthseat _evenhigher evenhigher"),
    ("BELOWGLASS", 73, "bell", "viol", "diver _hoodair hoodair diver _diver hoodair"),
    ("RATTLEFIN", 122, "bass", "reed", "chainfall ironjaw _ironjaw chainfall _chainfall ironjaw chainfall ironjaw"),
    ("BACKTOSHOW", 87, "reed", "harp", "countout emptyseat _emptyseat _countout emptyseat countout"),
    ("SEEDGLASS", 84, "harp", "bell", "panedrop dewline _panedrop panedrop _dewline dewline"),
    ("NAUTILUS", 126, "bass", "reed", "nautilus whipcoil _nautilus whipcoil _whipcoil nautilus nautilus whipcoil"),
    ("BUTTONROW", 148, "lute", "reed", "coatbuttons slipjig _coatbuttons sitinfront coatbuttons _slipjig slipjig sitinfront"),
    ("OFFING", 107, "reed", "lute", "searoom headway _searoom shoreward headway _headway searoom shoreward"),
    ("MOTHBEND", 119, "reed", "harp", "paperboats _paperboats overwater whitepages _overwater overwater paperboats whitepages"),
    ("TAMBOUR", 163, "lute", "reed", "armraised _armraised doubles hightongue doubles _doubles armraised hightongue"),
    ("TWOGLOVES", 116, "lute", "mallet", "sandstep _sandstep pushcart sandstep twoshifts _pushcart twoshifts sandstep"),
    ("FREETICK", 73, "viol", "bell", "offhour _offhour twoshifts _twoshifts offhour twoshifts _offhour offhour"),
    ("TIDEHOUSE", 108, "mallet", "reed", "postknock _postknock wetrail _wetrail wetrail postknock _wetrail postknock"),
    ("ALLHANDS", 96, "lute", "viol", "oarlock _oarlock postknock camehome _oarlock _camehome oarlock camehome"),
    ("LONGSTRIDE", 90, "reed", "viol", "hollows _hollows wetmoss hollows _wetmoss _hollows wetmoss catchup"),
    ("TWOKEEPERS", 136, "mallet", "reed", "flint _flint yew flint _yew yew _flint wetmoss"),
    ("ONEBEHIND", 96, "lute", "reed", "catchup _catchup waitforme catchup _wetmoss _waitforme waitforme catchup"),
    ("TWOENDS", 102, "lute", "reed", "twoends answerit _twoends shoreward _answerit twoends answerit _shoreward"),
    ("PEARLEAF", 108, "harp", "viol", "pearleaf lateplate _pearleaf shoreward twoends _lateplate warmcup stays"),
    ("LARKLOAF", 93, "lute", "reed", "larkloaf _larkloaf ovenbird larkloaf _ovenbird ovenbird _larkloaf ovenbird"),
    ("INWARD", 77, "harp", "viol", "shutflue _veska shutflue veska _shutflue veska _veska shutflue"),
    ("WAITABELL", 100, "mallet", "harp", "wornkey _wornkey whitebrick _threehomes wornkey _whitebrick _wornkey whitebrick"),
    ("THROUGHLEAD", 82, "harp", "viol", "throughlead _loftlight underfoot _throughlead _veska throughlead _underfoot underfoot"),
    ("LINENPART", 97, "lute", "harp", "linenpart _loftpart _linenpart loftpart _threehomes linenpart _linenpart loftpart"),
    ("KNUCKLES", 144, "mallet", "viol", "knuckles _secondhand knuckles secondhand _tongsdown secondhand _knuckles secondhand"),
    ("HOTCUP", 102, "harp", "reed", "hotcup _heel _larkloaf hotcup _throughlead _hotcup heel _heel"),
    ("ONEGLOVE", 75, "viol", "harp", "loftlight _veska emptycoat _loftlight veska _loftlight _emptycoat emptycoat"),
    ("MATCHSTICK", 92, "reed", "lute", "sixcoals threehomes _sixcoals _spoon sixcoals _threehomes threehomes _sixcoals"),
    ("SECONDARM", 132, "lute", "reed", "tongsup _tongsdown tongsup tongsdown _sixcoals tongsdown _tongsup tongsdown"),
    ("LINETENDER", 97, "viol", "harp", "floatpea washing _heardhim washing _floatpea _washing sixcoals washing"),
    ("TONGUETIED", 91, "reed", "lute", "spoon tiedrope _spoon _tiedrope spoon _runner tiedrope _spoon"),
    ("SUNONLEAD", 83, "harp", "mallet", "window _window rainward _spoon _rainward _window rainward window"),
    ("READOUT", 104, "viol", "harp", "spoon _heardhim tiedrope heardhim _runner heardhim _spoon heardhim"),
    ("GREYMILE", 102, "lute", "reed", "ashlace _ashlace runner ashlace _runner _ashlace runner ashlace"),
    ("HALFTEETH", 147, "mallet", "viol", "coaltail _forked forked _coaltail coaltail forked _coaltail _forked"),
    ("SILENTREED", 76, "reed", "harp", "pinprick _pinprick blankday _blankday pinprick _runner blankday _pinprick"),
    ("REDWAX", 138, "mallet", "viol", "redwax _redwax postdog redwax _postdog veska _postdog redwax"),
    ("WILLOWS", 80, "viol", "harp", "newtree cuttings _newtree _cuttings newtree cuttings"),
    ("PULL", 93, "lute", "harp", "lampskein turnpegs _lampskein turnpegs lampskein _turnpegs"),
    ("ONEBOOT", 113, "bell", "viol", "squareshoe _squareshoe foxecho _foxecho squareshoe foxecho"),
    ("MOONBOARD", 112, "lute", "reed", "wideplank twopoles _twopoles wideplank _wideplank twopoles"),
    ("PADDED", 168, "mallet", "bass", "hart _hart hare _hare hart hare _hart _hare"),
    ("WESTLIGHT", 92, "harp", "lute", "westlight roomkettle _westlight westlight _roomkettle roomkettle"),
    ("ISEL", 74, "bell", "viol", "portertime _portertime bluecoat _bluecoat portertime bluecoat"),
    ("BARLEYKEY", 102, "lute", "reed", "mold tooth _mold pause tooth _tooth mold pause"),
    ("CROSSSTEP", 164, "mallet", "bass", "plank otherfoot _plank plank _otherfoot otherfoot plank otherfoot"),
    ("OFFDUTY", 84, "harp", "bell", "sixbeds lastround _sixbeds sixbeds _lastround offduty"),
    ("REEDLOFT", 102, "harp", "reed", "thisend otherend _thisend thisend otherend letgo"),
    ("ELEPHANTS", 88, "mallet", "harp", "oneelephant howfaraway _oneelephant oneelephant howfaraway _howfaraway oneelephant"),
    ("SITSTILL", 92, "harp", "reed", "sitverystill lookatthat _sitverystill pencilsharp sitverystill _lookatthat pencilsharp sitverystill"),
    ("WARMROCK", 88, "reed", "harp", "warmtoes onlytheevening _warmtoes threebaths warmtoes _onlytheevening threebaths warmtoes"),
    ("SMALLCLASS", 144, "mallet", "reed", "howmanyfeet andonehat _howmanyfeet howmanyfeet andonehat _andonehat howmanyfeet andonehat"),
    ("LONGROAD", 72, "reed", "harp", "onelamp anotherlamp onelamp anotherlamp _onelamp anotherlamp"),
    ("TIPTOP", 132, "reed", "harp", "ontiptoe andthenup ontiptoe overthefields _ontiptoe andthenup overthefields ontiptoe"),
    ("HIDEANDSEEK", 118, "harp", "mallet", "keepstill waselbow _keepstill keepstill waselbow _waselbow keepstill waselbow"),
    ("HEREICOME", 152, "reed", "bell", "readyornot hereicome allofthem hereicome readyornot _hereicome allofthem hereicome"),
    ("SHHH", 104, "bass", "bell", "somebodyknows dontsay _somebodyknows somebodyknows dontsay _dontsay _somebodyknows dontsay"),
    ("SNOWFAIR", 154, "mallet", "lute", "laneup goathop _laneup supperbell laneup _goathop supperbell goathop"),
    ("BLOSSOM", 158, "harp", "mallet", "budding opening _budding beesagain budding _opening beesagain budding"),
]

def pitch(token):
    n = "c d ef g a b".index(token[0].lower())
    return 60 + n + 12*token[0].isupper() + token.count("#") - token[1:].count("b")


def arrange(theme, tempo, strings, lead, steps):
    beat = 60*22050 / tempo
    bars = [p for p in steps.split()]
    events = []
    def emit(at, instrument, key, duration, level):
        assert .002<level<.4 and 29<=key<=88
        events.append((round(at*beat), round(duration*beat), instrument, key, round(level*255)))

    rush = theme in ("CHASE","BOSS","ECLIPSE")
    quiet = theme in ("THROUGHLEAD","LINENPART","HUSH","NIGHT","WICK","WATCH","SKYWORKS","EXCHANGE","HOLD","MARCH","CHOIR","CRYPT","BRIAR","THORNWILD","COURT","WORKINGS","DEEP","DIM","COAST","LOOKING","CITY","VOICE","ARMORY","ROUND","KING","WINTER","DAWN","PASS","SALT","TIPTOE","TREASURE","PILLOW","STARS","CAVES","ISLES")
    dance = theme in ("INN","HEARTH","ORCHARD","POST","PARADE","BRANCHES","FAIR","SNOWDAY","GULLY","COTTAGE","NEIGHBOR","VISITS","SCHOOL","CONCERT","BLOSSOM","BUTTONROW")
    ticking = theme == "CLOCK"
    for line, code in enumerate(bars):
        chords_in_line, melody = phrases[code.strip("_")]
        harmony, tune = chords_in_line.split(), melody.split("/")
        assert len(harmony)==len(tune)==4
        for measure, (c, notes) in enumerate(zip(harmony, tune)):
            t = (line*4 + measure)*6
            root, fifth, third, top, color = chords[c]
            if t==0 and theme=="TITLE":
                emit(t, "bell",62,10,.139)
            # Bass ostinato and a slow inner voice that breathe between phrases.
            if not quiet or measure%2==0:
                emit(t,"drum" if rush else "bass",60 if rush else root,4,.195 if rush else .139)
            if not dance or line%2==0:
                emit(t+.01,"viol",root,5.38,.136 if rush else .086)
                if not rush and (line%2==0 or quiet):
                    emit(t+.12,"viol",fifth,5.45,.064)
            melody_notes = notes.split()
            assert len(melody_notes)==6,code
            for i, token in enumerate(melody_notes):
                if token in ".-" or code.startswith("_"):
                    continue
                count = 1
                while i+count < 6 and melody_notes[i+count]=="-":
                    count += 1
                key = pitch(token)
                player = lead if line not in (2,5) or rush else ("reed" if lead=="dulcimer" else "dulcimer")
                if rush:
                    key -= 12
                volume = .159 if player=="reed" else .19 if player=="viol" else .184
                emit(t+i+.023,player,key,count+(.17 if player in ("reed","viol") else 1.42),
                     volume*(1 if i%3==0 else .87)*(.7 if quiet else 1))
            # Finger patterns contain rests to leave the lead and the town audible.
            pattern = (top, fifth, third, top+7, third, color)
            if line in (1,5,6):
                pattern = (fifth, third, top+7, top, color, third)
            if measure==3 or line==3:
                pattern = (top, third, color, fifth, top+7, third)
            for i,key in enumerate(pattern):
                if quiet and i not in (0,3,5) or (quiet and i==5 and measure%2):
                    continue
                if rush and i in (3,4):
                    key -= 12
                if not rush and not dance and (i==(line+2)%6 or i==5 and measure==3):
                    continue
                level = .115 if i%3==0 else .081 if i%2 else .099
                emit(t+i+.041*(i%2),strings,key,1.7 if rush else 3.82,
                     level*(.73 if quiet else .82 if ticking else 1.05))
            if rush or dance and (line%2 or theme=="POST"):
                emit(t+3,"drum",65 if rush else 61,2,.146 if rush else .085)
                if rush:
                    emit(t+4.96,"drum",69,1.36,.082)
                    emit(t+3.065,"bass",fifth,2.24,.173)
                for v in (1.94,3.02,5.02):
                    emit(t+v,"shaker",58 if v>4 else 65,.67,.046)
            if theme == "EXCHANGE":
                if measure in (0, 2) and code != "decree":
                    for tap, note in enumerate((52, 59, 52 if measure == 0 else 64)):
                        emit(t+.012+tap*.735, "wood", note, .53, .071-tap*.009)
                if measure == 3 and line in (0, 1, 6, 7):
                    emit(t+4.88, "mallet", top+12, 2.88, .082)
            if theme == "FAIR":
                emit(t+.018, "wood", 52, .63, .068)
                emit(t+3.091, "wood", 60, .54, .046)
                if measure in (1, 3):
                    emit(t+4.057, "mallet", top+12, 1.92, .098)
                    emit(t+5.168, "mallet", top+19, 1.68, .089)
            if theme == "SKYWORKS":
                for j, key in enumerate((52, 57, 62, 69, 74)):
                    emit(t+j, "wood", key, .72, .05 if j%2 else .063)
                if measure in (0, 2) and line != 6:
                    emit(t+.012, "bell", top+12, 5.18, .086)
                if code.startswith("_"):
                    emit(t+2, "reed", color+12, 2.91, .086)
            if theme == "ECLIPSE" and measure == 0:
                for j,key in enumerate((62,57,52)):
                    emit(t+2*j, "bell", key, 3.09, .097)
            if theme=="WATCH":
                if measure == 0 and line in (0, 2):
                    for i, (key, level) in enumerate(((62,.092),(57,.082),(52,.068))):
                        emit(t + i*2, "bell", key, 3.6, level)
                if code == "guest" and measure in (0, 3):
                    emit(t + .09, "dulcimer", top + 12, 5.1, .12)
                    emit(t + 3.03, "mallet", third + 12, 3.78, .09)
                if code == "_shadows":
                    emit(t, "wood", 47, .72, .071)
                    emit(t + 2.94,"wood",56,.89,.052)
            if theme=="WICK" and not measure%2:
                emit(t+3.06,"bell",top+12,4.79,.065)
                emit(t+4.99,"reed",third+12,2.29,.061)
            if theme=="BRANCHES":
                emit(t+.061,"wood",57,.66,.093)
                emit(t+2.84,"wood",68,.83,.063)
                if measure in (1,3):
                    emit(t+3.082,"harp",top+19,1.72,.108)
            if theme=="PARADE":
                for offset in (0,2.86,3.08,5.03):
                    emit(t+offset, "wood", 60 if offset==0 else 65, .61, .097 if offset==0 else .064)
                if not line%2:
                    emit(t+3.05,"drum",65,2,.137)
            if theme == "FLIGHT":
                if measure == 0 and line in (0, 3, 5, 7):
                    emit(t + .037, "bell", top + 12, 5.8, .082)
                if line in (3, 4):
                    emit(t+3, "viol", third+12, 2.92, .104)
                if line in (1, 6) and measure > 1:
                    emit(t+2.94, "harp", top+19, 2.7, .109)
            if theme == "PASS" and measure in (0, 2):
                emit(t+3.03, "bell", top+12, 4.6, .052)
            if theme == "RAIN":
                # Two drips from the gutter that never quite agree.
                emit(t+1.5, "mallet", top+12, 1.1, .05)
                emit(t+(4.34 if measure%2 else 3.8), "wood", 69, .5, .036)
            if theme == "CONCERT":  # A drum for the feet, and everything else on top
                emit(t+.02, "drum", 45, .9, .13)
                emit(t+3.02, "drum", 52, .7, .08)
                if line % 2:
                    emit(t+.03, "string", third, 3.4, .06)
                if measure == 0:
                    emit(t+.04, "bell", top+12, 4, .05)
            if theme == "TEAPOT" and measure in (1, 3):  # The lid, rattling
                for rattle in (4.02, 4.5, 5.02):
                    emit(t+rattle, "mallet", top+12, .4, .046)
            if theme == "DRIPS":  # Three barrels, and none of them together
                emit(t+1.02, "mallet", top+12, 1, .045)
                emit(t+(4.02 if measure%2 else 3.52), "wood", 72, .4, .034)
            if theme == "ONETWOTHREE":  # ONE two three
                for k, step in enumerate((.02, 1.02, 2.02, 3.02, 4.02, 5.02)):
                    emit(t+step, "drum" if k % 3 == 0 else "wood", 45 if k % 3 == 0 else 70, .3, .075 if k % 3 == 0 else .024)
            if theme == "PLAYTIME":  # Somebody's skipping
                for hop in (.02, 1.5, 3.02, 4.5):
                    emit(t+hop, "wood", 76 if hop < 1 else 72, .3, .03)
            if theme == "COMEIN" and measure in (0, 2):  # A door, somewhere, going bang
                emit(t+3.02, "drum", 50, .6, .085)
            if theme == "HICCUPS" and measure in (1, 3):  # Hic
                emit(t+4.52, "drum", 57, .5, .1)
            if theme == "HALFWAY" and measure == 3:  # Somebody's wearing a bell
                emit(t+3.03, "bell", top+12, 2.6, .05)
                emit(t+4.52, "bell", top+7, 2, .034)
            if theme == "SNOWFAIR":  # Somebody's got sleigh bells on
                for jingle in (.02, 1.5, 3.02, 4.5):
                    emit(t+jingle, "bell", 86, .35, .03 if jingle < 1 else .018)
                if measure == 3:
                    emit(t+3.03, "bell", top+12, 3.4, .05)
            if theme == "OSIER":  # In go the oars
                emit(t+.02, "wood", 50, .6, .05)
                if measure in (0, 2):
                    emit(t+3.03, "mallet", top+12, 1.6, .05)
            if theme == "BLOSSOM" and measure in (0, 2):
                emit(t+4.52, "bell", top+19, 2.4, .034)
            if theme == "FALLING" and measure == 3:
                emit(t+3.4, "harp", top+12, 3, .06)
            if theme == "SNOWDAY" and measure in (1, 3):
                emit(t+3.02, "bell", top+12, 3.2, .06)
            if theme == "TIPTOE":
                emit(t+.02, "wood", 52, .5, .06)
                emit(t+(5.5 if measure==3 else 3.02), "wood", 57, .5, .042)
            if theme == "GULLY":
                emit(t+1.03, "wood", 64, .5, .075)
                emit(t+4.03, "wood", 64, .5, .066)
            if theme == "TWOGLOVES":
                emit(t+.02, "wood", 53, .24, .059)
                emit(t+3.02, "wood", 60, .19, .047)
            if theme == "FREETICK" and measure == 1:
                emit(t+2.01, "harp", 65, .8, .048)
            if theme == "MOTHBEND" and measure in (0, 2):
                emit(t+.011, "wood", 57, .41, .071)
                emit(t+2.04, "wood", 50, .55, .056)
            if theme == "TAMBOUR":
                emit(t+.03, "wood", 49, .31, .093)
                emit(t+1.55, "wood", 53, .48, .07)
                if measure == 3:
                    emit(t+4.04, "bell", 64, 1.28, .042)
            if theme == "OFFING" and measure == 1:
                emit(t+.02, "wood", 51, .48, .063)
                emit(t+3.04, "wood", 57, .51, .049)
            if theme == "BUTTONROW" and measure == 3:
                emit(t+4.04, "wood", 61, .56, .098)
                emit(t+5.04, "wood", 68, .51, .092)
            if theme == "TREASURE" and measure in (0, 3):
                for j in range(3):
                    emit(t+3+j*.5, "bell", top+(12, 15, 19)[j], 2.2, .05-.008*j)
            if theme == "NEIGHBOR" and measure == 0 and line in (0, 4, 7):
                emit(t+.02, "wood", 55, .5, .1)
                emit(t+2.02, "wood", 55, .5, .085)
            if theme == "STARS" and measure%2 == 0:
                emit(t+4.51, "harp", top+19, 3, .062)
            if ticking:
                emit(t,"wood",56,1,.067)
                emit(t+3,"wood",62,1,.053)
    return round(beat*len(bars)*24), sorted(events)


def check_names():
    # A later dictionary entry can silently replace a phrase in a very
    # old song. Inspect the written labels before generating any notes.
    import ast
    for entry in ast.parse(Path(__file__).read_text()).body:
        if isinstance(entry, ast.Assign) and isinstance(entry.value, ast.Dict):
            used = {}
            for key in entry.value.keys:
                name = ast.literal_eval(key)
                if name in used:
                    raise ValueError(f"Repeated {name!r} on lines {used[name]} and {key.lineno}")
                used[name] = key.lineno
    names = [p[0] for p in pieces]
    if len(set(names)) != len(names):
        raise ValueError("Two tunes share an ID")


def compile_book():
    check_names()
    with Path("build/score.h").open("w") as f:
        print("// Score and durations from tools/score.py",file=f)
        print("static const ScoreNote notes[] = {",file=f)
        index, total = [],0
        for name, *plan in pieces:
            duration, events = arrange(name,*plan)
            assert events[-1][0] < duration
            index.append((name,total,len(events),duration))
            total += len(events)
            for stamp, length, clip, key, gain in events:
                print("{%d,%d,S_%s,%d,%d},"%(stamp,length,clip.upper(),key,gain),file=f)
        print("};\nstatic const Piece pieces[THEMES] = {",file=f)
        for name,start,count,end in index:
            print("[M_%s]={%d,%d,%d},"% (name,start,count,end),file=f)
        print("};",file=f)
        print("%d cues, %d notes, %.1f minutes" %
              (len(pieces),total,sum(x[-1] for x in index)/(60*22050)))


if __name__ == "__main__":
    compile_book()
