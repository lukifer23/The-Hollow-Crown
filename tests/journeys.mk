# Adding a journey relinks the three test drivers without invalidating
# every object built with the compiler settings in tools/compile.mk.
CHECKS := src/platform/replay.c tests/adventure.c tests/itinerary.c tests/region.c tests/return.c \
    tests/movement.c tests/journal.c tests/continuity.c tests/reach.c tests/signposts.c tests/detours.c \
    tests/pilot.c tests/village.c tests/market.c tests/hush.c tests/friends.c tests/hunt.c \
    tests/fencing.c tests/feel.c tests/archery.c tests/recital.c tests/roads.c tests/ride.c \
    tests/wild.c tests/fieldbook.c tests/listener.c tests/river.c tests/snow.c tests/spar.c \
    tests/inscribe.c tests/parade.c tests/foundry.c tests/kite.c tests/trail.c tests/quilt.c \
    tests/weave.c tests/forest.c tests/glide.c tests/kestrel.c tests/longroad.c tests/ridge.c \
    tests/crossing.c tests/livingday.c tests/secondchance.c tests/unmarked.c tests/mill.c \
    tests/school.c tests/postmark.c tests/homestead.c tests/detour.c tests/naturalist.c \
    tests/odyssey.c tests/visitors.c tests/lark.c tests/procession.c tests/pasture.c \
    tests/hedges.c tests/sunmarks.c tests/counting.c tests/bellcut.c tests/social.c \
    tests/line.c tests/saltwake.c tests/flags.c tests/tern.c tests/decorator.c tests/pottery.c \
    tests/watch.c tests/sailback.c tests/refusal.c tests/notices.c tests/forks.c tests/barley.c \
    tests/orbits.c tests/vesper.c tests/nightprint.c tests/knock.c tests/owlhold.c \
    tests/march.c tests/roadside.c tests/choir.c tests/crypt.c tests/duels.c tests/beats.c tests/briar.c tests/lodge.c \
    tests/ember.c tests/deep.c tests/coast.c tests/city.c tests/table.c tests/again.c \
    tests/discover.c tests/homes.c tests/callers.c tests/visits.c tests/neighbors.c \
    tests/gully.c tests/trove.c tests/skies.c tests/pets.c tests/fireside.c tests/hollow.c \
    tests/threads.c tests/seasons.c tests/band.c tests/parlor.c tests/together.c \
    tests/homecoming.c tests/snowfair.c tests/teapot.c tests/sea.c tests/dawdle.c tests/topsy.c \
    tests/um.c tests/skyful.c tests/heard.c tests/hophill.c tests/postroads.c tests/warmrock.c \
    tests/kinds.c tests/winds.c tests/peak.c tests/crosswinds.c tests/roost.c tests/nightpost.c \
    tests/casebook.c tests/minute.c tests/yard.c tests/pockets.c tests/thirdcup.c \
    tests/curtain.c tests/crosscurrent.c tests/hammer.c tests/thursday.c tests/longtable.c \
    tests/tallrain.c tests/sundrift.c tests/trestle.c tests/farstep.c tests/sleeve.c tests/pear.c tests/ashbank.c tests/bellows.c tests/abbey.c tests/furnace.c tests/audience.c tests/palace.c tests/palacewalk.c tests/glove.c tests/white.c tests/practice.c tests/fieldcraft.c tests/watchwalk.c tests/wheelchecks.c tests/cratewalk.c tests/settingwalk.c tests/settingchecks.c tests/flockwalk.c tests/watchchecks.c tests/driverchecks.c tests/driverwalk.c tests/parcelwalk.c tests/parcelchecks.c tests/buttonchecks.c tests/buttonwalk.c tests/sitwalk.c tests/slatewalk.c tests/slatechecks.c tests/lamps.c tests/lampride.c tests/postwalk.c tests/letterwalk.c tests/postchecks.c tests/letterchecks.c tests/manners.c tests/money.c tests/cooking.c tests/tackle.c tests/show.c \
    tests/news.c tests/everybody.c tests/bustle.c tests/whatnext.c tests/isles.c \
    tests/hillside.c tests/housemate.c tests/trades.c tests/caravan.c tests/merchant.c \
    tests/jobs.c tests/ruins.c tests/milestones.c tests/voices.c tests/longwatch.c tests/rival.c tests/styles.c tests/livings.c
