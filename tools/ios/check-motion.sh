#!/usr/bin/env bash
# Continuous stretches of real gameplay and explicit transitions.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"
mkdir -p "${REVIEW_DIR:-build/motion}"
suite=$(mktemp -d "${REVIEW_DIR:-build/motion}/check.XXXXXX")
export REVIEW_DIR="$suite"
export REVIEW_WIDTH="${REVIEW_WIDTH:-864}" REVIEW_HEIGHT="${REVIEW_HEIGHT:-594}"
export REVIEW_QUALITY="${REVIEW_QUALITY:-2}" REVIEW_WARMUP=30
echo "Motion evidence in $suite"
pair() {
    local root="$suite/$1-$2-$REVIEW_WARMUP"
    mkdir -p "$root"
    local -x REVIEW_DIR="$root"
    ./tools/ios/motion.sh "$@" 60
    ./tools/ios/motion.sh "$@" 120
    local flags=(--continuous)
    if [[ "$1" == lowcrypt ]]; then
        local enemy
        case "$2" in
            anchorSwing) enemy=undertow ;;
            sentinelSwing) enemy=sentinel ;;
            wispSpark) enemy=wisp ;;
            *) return 2 ;;
        esac
        ./tools/ios/motion.sh "$@" 30
        flags+=(--lit-room 35 --crypt "$enemy" --hz30 "$root/$1-$2-30Hz."*)
    fi
    case "$1-$2" in
        livingday-noon | snow-ice) flags+=(--footsteps) ;;
        forest-tide) flags+=(--activity city) ;;
        warmbrick-cheaperLine) flags+=(--activity keepsake) ;;
        odyssey-engraving) flags+=(--activity engraving) ;;
        snow-skating | river-goldboat | warmrock-offTheTopStep | playtime-ringsOfSteam | forest-curl | midwinter-fiveHoops) flags+=(--activity ride) ;;
        weatherbook-snowman) flags+=(--crossing) ;;
        adventure-guardian) flags+=(--keeper) ;;
        adventure-vault | adventure-archive | lark-inClass) flags=(--door) ;;
        keeper-choirFirst) flags+=(--lit-room 34) ;;
        hammer-glassInTheMorning) flags+=(--lit-room 128) ;;
        longtable-withAKitchen) flags+=(--lit-room 130) ;;
        hunt-parry | hunt-lunge | hunt-arrow | trail-eaststring) flags+=(--combat "$2") ;;
        wings-* | kite-* | nightpost-* | crosswinds-* | peak-*) flags+=(--flight) ;;
    esac
    case "$1-$2" in
        keeper-choirFirst | hammer-glassInTheMorning | longtable-withAKitchen | weatherbook-inTheRain | hunt-*) flags+=(--hair loose) ;;
        trail-goldroad | trail-eaststring) flags+=(--hair hood) ;;
    esac
    python3 ./tools/ios/motion.py "${flags[@]}" "$root/$1-$2-60Hz."* "$root/$1-$2-120Hz."*
}
weapon() {
    local root="$suite/$1-$2-visor$REVIEW_FIRST_PERSON" hz
    mkdir -p "$root"
    local -x REVIEW_DIR="$root"
    for hz in 30 60 120; do
        ./tools/ios/motion.sh "$@" "$hz"
    done
    python3 ./tools/ios/motion.py --weapons "$2" --continuous --hz30 "$root/$1-$2-30Hz."* \
        "$root/$1-$2-60Hz."* "$root/$1-$2-120Hz."*
}
if [[ ${1:-} == --shelves ]]; then
    for mode in left right; do
        export REVIEW_DIR="$suite/$mode" REVIEW_STICK="$mode" REVIEW_FIRST_PERSON=0 REVIEW_STEADY=0
        mkdir "$REVIEW_DIR"
        for mark in humbugKitten shadowKitten wardrobeKitten hatboxKitten breadKitten cuckooKitten; do
            for hz in 30 60 120; do
                ./tools/ios/motion.sh opendoors "$mark" 97 9 "$hz"
            done
        done
    done
    python3 ./tools/ios/arrival_motion.py --shelves "$suite"
    exit
fi
if [[ ${1:-} == --arrivals ]]; then
    for mode in left right steady eyes; do
        export REVIEW_DIR="$suite/$mode" REVIEW_STICK=left REVIEW_FIRST_PERSON=0 REVIEW_STEADY=0
        rates=(30 60 120)
        case "$mode" in
            right) export REVIEW_STICK=right ;;
            steady) export REVIEW_STEADY=1; rates=(60) ;;
            eyes) export REVIEW_FIRST_PERSON=1; rates=(60) ;;
        esac
        mkdir "$REVIEW_DIR"
        for hz in "${rates[@]}"; do
            ./tools/ios/motion.sh hereicome highTide 260 4 "$hz"
            ./tools/ios/motion.sh warmrock notMuchOfIt 66 48 "$hz"
        done
    done
    python3 ./tools/ios/arrival_motion.py "$suite"
    exit
fi
if [[ ${1:-} == --weapons ]]; then
    for lens in 0 1; do
        export REVIEW_FIRST_PERSON="$lens"
        weapon hunt arrow 87 76
        weapon trail eaststring 52 66
        weapon hunt parry 61 59
        # Put Great Toll's contact on a sampled tick even at 30 Hz.
        weapon foundry clang 39 40
        weapon spar staff 26 29
        # Tick 1572 is the cut from the menu. Start on the next
        # continuous play tick, before the staff starts to rise.
        weapon weave boltShot 15 34
        weapon parade returnShot 42 44
        weapon panreturn panReturn 47 58
    done
    exit
fi
if [[ ${1:-} == --guests ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for lens in front left right back field; do
        export REVIEW_DIR="$suite/$lens" REVIEW_GUEST_VIEW="$lens"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh stride byTheMapmaker 236 4 "$hz"
            ./tools/ios/motion.sh stride greetingHollis 128 90 "$hz"
        done
    done
    export REVIEW_DIR="$suite/clean" REVIEW_SCENE_ONLY=1
    REVIEW_GUEST_VIEW=front ./tools/ios/motion.sh stride byTheMapmaker 236 4 60
    REVIEW_GUEST_VIEW=left ./tools/ios/motion.sh stride greetingHollis 128 90 60
    python3 ./tools/ios/guest_motion.py "$suite"
    exit
fi
if [[ ${1:-} == --threads ]]; then
    export REVIEW_WALK=1 REVIEW_THREADS=1 REVIEW_SCENE_ONLY=1 REVIEW_FIRST_PERSON=0
    if [[ "$REVIEW_QUALITY" != 2 && "$REVIEW_QUALITY" != 3 ]]; then
        echo "The Knot and mantle traces require High or the top profile." >&2
        exit 2
    fi
    for lens in normal shoulder profile rear; do
        export REVIEW_DIR="$suite/$lens"
        unset REVIEW_WALK_VIEW
        if [[ "$lens" != normal ]]; then export REVIEW_WALK_VIEW="$lens"; fi
        for hz in 30 60 120; do
            ./tools/ios/motion.sh stride onTheBank 580 64 "$hz"
        done
    done
    python3 ./tools/ios/cloth_motion.py "$suite"
    exit
fi
if [[ ${1:-} == --stride ]]; then
    export REVIEW_WALK=1 REVIEW_FIRST_PERSON=0
    captures=()
    for lens in normal right front rear; do
        export REVIEW_DIR="$suite/$lens"
        unset REVIEW_WALK_VIEW
        if [[ "$lens" != normal ]]; then export REVIEW_WALK_VIEW="$lens"; fi
        for hz in 30 60 120; do
            ./tools/ios/motion.sh stride leavingTheBell 24 808 "$hz"
            captures+=("$REVIEW_DIR/stride-leavingTheBell-${hz}Hz."*)
        done
    done
    python3 ./tools/ios/stride_motion.py "${captures[@]}"
    export REVIEW_DIR="$suite/bridge" REVIEW_WALK_VIEW=front
    captures=()
    for hz in 30 60 120; do
        ./tools/ios/motion.sh stride onTheBank 6 150 "$hz"
        captures+=("$REVIEW_DIR/stride-onTheBank-${hz}Hz."*)
    done
    python3 ./tools/ios/stride_motion.py --bank "${captures[@]}"
    exit
fi
if [[ ${1:-} == --hill ]]; then
    export REVIEW_HILL=1
    for hz in 30 60 120; do
        ./tools/ios/motion.sh stride onTheHill 24 272 "$hz"
    done
    d="$suite/stride-onTheHill"
    python3 ./tools/ios/hill_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    exit
fi
if [[ ${1:-} == --rime ]]; then
    export REVIEW_RIME=1 REVIEW_SCENE_ONLY=1
    for clip in wings:69:216 banking:44:148 swift:205:1 gate:244:1; do
        IFS=: read -r name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh kite "$name" "$before" "$after" "$hz"
        done
        d="$suite/kite-$name"
        python3 ./tools/ios/rime_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --rowan ]]; then
    export REVIEW_ROWAN=play REVIEW_SCENE_ONLY=0
    for clip in crossing:hartJump:58:70 ride:hartbridge:114:1 ride:meadowrace:112:114 \
                ride:newbest:105:1 ride:homeward:64:151 bridle:westBank:46:80 bridle:underTheSun:180:170; do
        IFS=: read -r route name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
        done
        d="$suite/$route-$name"
        python3 ./tools/ios/rowan_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --shepherd ]]; then
    for clip in herdSong:0:112 gather:69:351 liftOff:119:534 rideAlong:355:295; do
        IFS=: read -r name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh sail "$name" "$before" "$after" "$hz"
        done
        d="$suite/sail-$name"
        python3 ./tools/ios/shepherd_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --trails ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for clip in hunt:arrow:123:128 weave:visorLash:61:97 lowcrypt:wispSpark:80:179; do
        IFS=: read -r route name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
        done
        d="$suite/$route-$name"
        python3 ./tools/ios/trail_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --wings ]]; then
    export REVIEW_SIGNAL=wings REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for clip in hunt:arrow:123:128 parade:kites:12:227 weave:visorLash:61:161; do
        IFS=: read -r route name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
        done
        d="$suite/$route-$name"
        python3 ./tools/ios/wing_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --finds ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for row in "harrowAsleep 298" "spoutAsleep 306" "draughtAsleep 350" "harpAsleep 372"; do
        read -r name lead <<<"$row"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh dotsbook "$name" "$lead" 2 "$hz"
        done
        d="$suite/dotsbook-$name"
        python3 ./tools/ios/find_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --spout ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=1 REVIEW_HOLLOW=front
    for hz in 30 60 120; do
        ./tools/ios/motion.sh dotsbook downTheDrain 232 714 "$hz"
    done
    d="$suite/dotsbook-downTheDrain"
    python3 ./tools/ios/spout_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    exit
fi
if [[ ${1:-} == --harrow ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for hz in 30 60 120; do
        ./tools/ios/motion.sh dotsbook harrowRush 140 1054 "$hz"
    done
    d="$suite/dotsbook-harrowRush"
    python3 ./tools/ios/harrow_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    exit
fi
if [[ ${1:-} == --corrie ]]; then
    export REVIEW_FIRST_PERSON=0 REVIEW_SCENE_ONLY=0
    for hz in 30 60 120; do
        ./tools/ios/motion.sh dotsbook slam 60 230 "$hz"
    done
    d="$suite/dotsbook-slam"
    python3 ./tools/ios/corrie_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    exit
fi
if [[ ${1:-} == --coffer ]]; then
    for lens in 0 1; do
        export REVIEW_FIRST_PERSON="$lens" REVIEW_SCENE_ONLY=0 REVIEW_DIR="$suite/visor$lens"
        for hz in 30 60 120; do
            # Land on the claim and first frame back even at 30 Hz.
            ./tools/ios/motion.sh hunt hoard 198 72 "$hz"
        done
        d="$REVIEW_DIR/hunt-hoard"
        python3 ./tools/ios/coffer_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --patrol ]]; then
    export REVIEW_SIGNAL=play REVIEW_SCENE_ONLY=0
    for lens in 0 1; do
        export REVIEW_DIR="$suite/visor$lens" REVIEW_FIRST_PERSON="$lens"
        for clip in hunt:parry:180:96; do
            IFS=: read -r route name before after <<<"$clip"
            for hz in 30 60 120; do
                ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
            done
            d="$REVIEW_DIR/$route-$name"
            python3 ./tools/ios/patrol_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
        done
    done
    exit
fi
if [[ ${1:-} == --hounds ]]; then
    for view in play profile; do
        export REVIEW_HOUNDS="$view" REVIEW_SCENE_ONLY=0
        if [[ "$view" == profile ]]; then export REVIEW_SCENE_ONLY=1; fi
        export REVIEW_DIR="$suite/$view"
        for clip in stride:houndBite:152:150 foundry:hunt:110:76 parade:lane:48:106; do
            IFS=: read -r route name before after <<<"$clip"
            for hz in 30 60 120; do
                ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
            done
            d="$REVIEW_DIR/$route-$name"
            python3 ./tools/ios/hound_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
        done
    done
    exit
fi
if [[ ${1:-} == --shades ]]; then
    for hz in 30 60 120; do
        REVIEW_SHADES=1 REVIEW_UNLIT=1 \
            ./tools/ios/motion.sh underdeep bigDim 174 376 "$hz"
    done
    REVIEW_SHADES=restart REVIEW_UNLIT=1 REVIEW_DIR="$suite/reset" \
        ./tools/ios/motion.sh underdeep bigDim 174 376 60
    d="$suite/underdeep-bigDim"
    python3 ./tools/ios/shades_motion.py "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.* \
        "$suite"/reset/underdeep-bigDim-60Hz.*
    exit
fi
if [[ ${1:-} == --unlit ]]; then
    for clip in snufferPuff:284:340:1:0 smallDim:342:12:82-left:1; do
        IFS=: read -r name before after lens clean <<<"$clip"
        for hz in 30 60 120; do
            REVIEW_UNLIT="$lens" REVIEW_SCENE_ONLY="$clean" \
              ./tools/ios/motion.sh underdeep "$name" "$before" "$after" "$hz"
        done
        d="$suite/underdeep-$name"
        python3 ./tools/ios/unlit_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --wolves ]]; then
    export REVIEW_WOLVES=1
    for clip in wardens:kevinWalks:152:166:0 wardens:eastWolf:141:119:0 \
                wolfpack:ashWolf:164:188:0 owlhold:wolfTrot:585:480:1; do
        IFS=: read -r route name before after lens <<<"$clip"
        for hz in 30 60 120; do
            REVIEW_FIRST_PERSON="$lens" ./tools/ios/motion.sh "$route" "$name" "$before" "$after" "$hz"
        done
        d="$suite/$route-$name"
        python3 ./tools/ios/wolf_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --warden ]]; then
    export REVIEW_WARDEN=1
    for clip in riverWarden:94:213 softBop:90:695; do
        IFS=: read -r name before after <<<"$clip"
        for hz in 30 60 120; do
            ./tools/ios/motion.sh keeper "$name" "$before" "$after" "$hz"
        done
        d="$suite/keeper-$name"
        python3 ./tools/ios/warden_motion.py "$name" "$d"-30Hz.* "$d"-60Hz.* "$d"-120Hz.*
    done
    exit
fi
if [[ ${1:-} == --watch ]]; then
    paths=()
    for q in 0 1 2 3; do
        REVIEW_QUALITY="$q" REVIEW_DIR="$suite/q$q" ./tools/ios/motion.sh lowcrypt anchorSwing 1924 364 60
        paths+=("$suite/q$q/lowcrypt-anchorSwing-60Hz."*)
    done
    python3 ./tools/ios/march.py "${paths[@]}"
    exit
fi
if [[ ${1:-} == --passage ]]; then
    for hz in 30 60 120; do
        ./tools/ios/motion.sh lowcrypt anchorSwing 2460 1550 "$hz"
    done
    dir="$suite/lowcrypt-anchorSwing"
    python3 ./tools/ios/motion.py --passage --hz30 "$dir"-30Hz.* "$dir"-60Hz.* "$dir"-120Hz.*
    exit
fi
if (( $# )); then
    echo "Usage: tools/ios/check-motion.sh [--arrivals|--shelves|--passage|--watch|--weapons|--warden|--wolves|--unlit|--shades|--trails|--wings|--finds|--spout|--harrow|--corrie|--coffer|--patrol|--hounds|--rowan|--rime|--shepherd|--stride|--guests|--threads|--hill]" >&2
    exit 2
fi
# Test the three shared shadow projections as the camera moves through
# the choir, the willow beds and the galley staircase.
pair keeper choirFirst 18 131
pair hammer glassInTheMorning 9 65
pair longtable withAKitchen 126 87
# Start with a cold arrival, then compare continuous stretches at both rates.
REVIEW_WARMUP=0 pair trail goldroad 100 10
pair trail goldroad 100 80
pair weatherbook inTheRain 47 85
pair hunt parry 61 59
pair hunt lunge 80 95
pair hunt arrow 87 76
pair trail eaststring 52 66
pair village kettle 0 48
pair warmbrick cheaperLine 18 1
pair odyssey engraving 72 1
pair adventure vault 64 58
pair adventure clock 2 156
pair adventure guardian 7 210
pair adventure archive 13 63
pair lowcrypt sentinelSwing 112 175
pair lowcrypt anchorSwing 142 328
pair lowcrypt wispSpark 80 179
pair lark inClass 190 8
pair nightprint shieldRoom 12 32
pair livingday noon 0 184
pair snow ice 92 50
pair weatherbook snowman 259 8
pair crosswinds threadTheNeedle 45 42
pair kite banking 35 42
pair nightpost overTheFerry 47 55
pair nightpost snaplock 50 50
pair peak hail 43 34
pair wings rightOverTheTop 47 44
# Moving cameras, measured on each side of the 60 Hz simulation tick.
pair snow skating 20 6
pair river goldboat 47 49
pair warmrock offTheTopStep 73 69
pair playtime ringsOfSteam 51 65
pair forest curl 90 93
pair midwinter fiveHoops 24 7
pair forest tide 65 59
