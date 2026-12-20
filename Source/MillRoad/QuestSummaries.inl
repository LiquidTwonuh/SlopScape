// Indexed by the same region and local quest order as Jobs.
static constexpr const TCHAR* Summaries[]={
 // Copperhill
 TEXT("Follow the sound of the cracked bell to West watch and recover Mara's flour before the ovens cool."), // 0  The Split Bell
 TEXT("Ask Pip about the clay in six supper bowls and slip past the patrols to find the missing watchmen."), // 1  A Table for Twelve
 TEXT("Break the raiders' grip on the pit and send up a flare to guide the six watchmen home."), // 2  Six Names in Clay
 TEXT("Take the brass tongue from the pit, face Flintjaw and decide how to silence the bell for good."), // 3  Under the Millstone
 TEXT("Follow the gull's white trail up Mill Road and fetch Pip's glass eye from the watch roof."), // 4  The Gulls' Ransom
 TEXT("Draw water by the Copperhill waystone and bring Iris two herbs to test the well for blood."), // 5  Spring Fever
 TEXT("Track Brackenjaw through the den by scraps of blue fleece and put an end to his raids on the flock."), // 6  A Red Trail
 TEXT("Seek out Uma at Ochre Steps and fill Orla's crock with salt to keep the rabbit from spoiling."), // 7  A Pinch of Salt
 TEXT("Gather teeth from two Copperhill beasts and bring Bram ore to test the bite marks in a ploughshare."), // 8  Soft Iron
 TEXT("Show Jory the drowned sailor's penny and watch the tide at Foxhaven for a boat long overdue."), // 9  Hole in a Penny
 // Emberwood
 TEXT("Examine the carving inside a washed-up barrel and trace its last journey through Fenn's tally."), // 10  A Barrel of Air
 TEXT("Follow the levy cart from Tanner Hollow and fight through the cordon to learn how the casks were sealed."), // 11  Eight on the Rope
 TEXT("Bring down Briarback and signal Fenn when the tide can carry eight hidden passengers to safety."), // 12  The Last Pressing
 TEXT("Ask Ada Reed how to track Old Ciderfang and take back the iron rim he wears around his neck."), // 13  A Shoe for a Boar
 TEXT("Search the chimney at Autumnrest and let a black feather lead you to the child who lost a slipper."), // 14  Feathers in the Flue
 TEXT("Cut a comb of bitter honey at Honeycut and bring Val two herbs to dress a hand mangled in the press."), // 15  Honey for the Hurt
 TEXT("Mark a straight bough in the Last Orchard and bring Dill timber for a young sailor's tiller."), // 16  The Sweetest Helm
 TEXT("Hunt the beasts of Emberwood and trace their collars to whoever cut them from watch leather."), // 17  A Collar of Thorns
 TEXT("Compare the bell keeper's list with Dill's launch dates to learn how he foresees a shipwreck."), // 18  The Belfry Debt
 TEXT("Ask Sella how to feed an old cart mule and help Nessa pay out a pension in trail meals."), // 19  A Very Patient Mule
 // Sunscar Mesa
 TEXT("Scrape salt from the rope at Sandwell and find where the fresh water leaves the Broken Aqueduct."), // 20  Two Empty Buckets
 TEXT("Borrow Kit's chalk to copy the lock at Golden Bastion and bring Sura iron for a new sluice key."), // 21  The Thirst Tax
 TEXT("Slip into Ochre Steps unseen and lay a chalk trail to draw the tithe men away from the forge."), // 22  Chalk and Bones
 TEXT("Fight past the raiders and the Brass Tithe to find the writ that gives the Crown its claim on the water."), // 23  The Water Court
 TEXT("Slay the Scourge of Salt and decide who gets the first fresh water through the sluice."), // 24  A Cup for the Road
 TEXT("Stop Uma from serving a pot of stew laced with dye and fetch white salt from the Salt Gardens."), // 25  The Red Jar
 TEXT("Listen for bells along the drowned road at Sun Quay and pry a toll coin from the stones."), // 26  The Last Toll
 TEXT("Collect Nim's sack of snow in Cairnsend and help Illa mend the torn seam for a sail."), // 27  A Sail of Snow
 TEXT("Hunt Kesh from Caravan Stop and light a flare to show the caravan where the mule driver fell."), // 28  The Mule's Share
 TEXT("Watch the noon sky from Sky Ladder and trace a hand-shaped shadow to the Throne of Glass."), // 29  Black Noon
 // Rimewatch
 TEXT("Ask Olvi about Hal's missing brother and follow the sledge tracks in search of his other glove."), // 30  The Empty Sledge
 TEXT("Count the whistles at the Bells of Winter and hum the extra note for Bryn to learn its meaning."), // 31  A Fourth Note
 TEXT("Clear the beasts from the Blue Cut and listen at the shaft for a sign of life beneath the ice."), // 32  The Ice Below
 TEXT("Take the winch back from the Jarl and bring down Hailbringer so the rescue crew can reach Hal's brother."), // 33  Twelve Coats Down
 TEXT("Measure the ice at Frosthaven and salvage a painted plank to learn what sank the ship."), // 34  Below the Black Stripe
 TEXT("Get Edla's winter pattern and four hides so Eira can wrap the paws of a courier's dogs."), // 35  Four Warm Feet
 TEXT("Slip quietly into Cairnsend and scrape the ice to see who watches Nim's lost silver from below."), // 36  The Coin Under the Ice
 TEXT("Kill Rimehowl and signal the wharf so the night watch can light their stoves in peace."), // 37  Wake the Wharf
 TEXT("Gather a barrel of fallen apples in Autumnrest to repay Rusk for the sleeve Bryn's dog ate."), // 38  For a Missing Sleeve
 TEXT("Search the drifts at Long Winter and scatter the raiders to learn why a marching column left no tracks."), // 39  When the Snow Stands Up
 // Verdant Deep
 TEXT("Inspect the stumps in Pollen Grove and take Oli a cutting to learn why bones grow under the bark."), // 40  The Road That Grew Back
 TEXT("Follow the turning Lantern Caps to the missing gravestones and stop the Rootbinder's work."), // 41  Carved in Green
 TEXT("Fell the Walking Grove and mark a resting place for the dead whose graves have wandered."), // 42  A Place to Lie
 TEXT("Salvage the broken line at Lilyport and bring Fio enough cord to moor the floating kitchen garden."), // 43  Unmoored
 TEXT("Show Marta the brass key from Ansel's boot to learn what business a frog has at a Starwell inn."), // 44  The Lodger
 TEXT("Approach the herd quietly and cut a living snare at Orchid Den to track the beast behind it."), // 45  A Bell for the Deer
 TEXT("Trace the blue flecks in Ansel's bread to Sporefen and watch a fresh bloom open in Fernlight."), // 46  Blue on the Crust
 TEXT("Commission an iron pestle from Moss so Udo can grind the gum that seals a ship's seams."), // 47  Gum and Gunwales
 TEXT("Drive off the scouts and stand watch at Fernlight until the young wrens dare to leave the nest."), // 48  One Last Clutch
 TEXT("Gather red salt at the Salt Gardens and bring Oli herbs to draw a vine from a labourer's thumb."), // 49  Salt for the Wound
 // Nightglass
 TEXT("Fish a pay chit out of Starwell and check its seal at Prism Ford to learn why two sailors drew one wage."), // 50  Twice the Change
 TEXT("Examine the nicks in Marta's seal and slip away to the Orbits to see what shadow it casts."), // 51  A Blind Man's Mark
 TEXT("Fetch a dry lamp from Violet Vale and flash it twice at Night Wharf to guide the sunken boats to port."), // 52  A Berth for No One
 TEXT("Take the Mirror Castellan's key and break the Hollow Crown's hold on the drowned men of Starwell."), // 53  The Room Behind the Wall
 TEXT("Borrow bottled light from Aven and use it in Witchwood to flush out a customer's missing shadow."), // 54  Looking for a Shadow
 TEXT("Watch a star fall at the Orbits and hunt the beast that feeds on the light above Nightglass."), // 55  The Wrong Way Up
 TEXT("Cut the keel mark from the warm driftwood at Night Wharf and ask Skeld which ship it came from."), // 56  Warm Wood
 TEXT("Set out two meals at the forge and sit with Marta to see who eats Hobb's supper while he works."), // 57  Supper for Two
 TEXT("Check the grave at Hushed Keep and hunt down the crown that lets a guard wear his dead brother's face."), // 58  A Crown of Borrowed Faces
 TEXT("Carry the jars to Night Wharf unseen and ask Aven why one still sings after the ferry has gone."), // 59  Lantern Tax
 // The Cinder Throne
 TEXT("Count the masts at Black Anchorage and ask Cora why a ship missing from the harbour still draws pay."), // 60  One Mast Too Many
 TEXT("Follow the cart tracks on Soot Road to the Quiet Forge and recover a link of the Widow's missing chain."), // 61  The Widow's Cargo
 TEXT("Ask Enna to read the names in the keel and heat the iron at the Ribs of the Titan to hear what answers."), // 62  A Name in Hot Iron
 TEXT("Defeat the Oathbreaker, recover the royal adze and bring Maud timber for the crew's new ship."), // 63  A Ship of Charcoal
 TEXT("Slay the Ashen Sovereign and burn the war writ so Maud can finally settle the crew's wages."), // 64  The Unpaid Crew
 TEXT("Find the stone left in place of Ysol's bread and ask Orrin to name the hand that marked it."), // 65  Under the Hearth
 TEXT("Test the wind with a wet sheet at Ashfang to see whether the children of Coalheart can play outside."), // 66  Wind Written in Ash
 TEXT("Learn how Orla wraps a meal on Mill Road and help Tansy feed a smith who keeps his gloves on."), // 67  The Coldest Lunch
 TEXT("Follow smoking hoofprints from the trough at Crucible and hunt down the beast that fouled the water."), // 68  What the Beast Drank
 TEXT("Shake off the wreckers and send up a flare so Perrin can rescue a child stranded off Furnace Reef."), // 69  The Last Dry Match
};
static_assert(UE_ARRAY_COUNT(Summaries)==UE_ARRAY_COUNT(Jobs));
