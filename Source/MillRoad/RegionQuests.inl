// Save IDs are region * 10 + local index. Keep the row order stable.
// Each prerequisite is relative to this region. Givers use the same role IDs as Talk.cpp.
const FQuest Jobs[] = {
 // Copperhill
 // 0  Mara
 {TEXT("The Split Bell"), TEXT("My flour wagon's stuck. They took the sacks when the cracked bell rang. Fetch them before the ovens go cold."),
  TEXT("Six sacks. They kept the seventh. See the crown burnt into the cord? The King's Share."), 8, true, -1, {
   {Action::KeepWatch, 0, 5, 5, TEXT("Listen for the cracked bell at West watch")},
   {Action::Recover, 0, 5, 1, TEXT("Recover Mara's flour under the watch roof")},
  }},
 // 1  Mara
 {TEXT("A Table for Twelve"), TEXT("Orla laid twelve places for the watch. Six men ate. Six bowls came back full of clay."),
  TEXT("That pit was a granary in the war. My gran used to back her wagon right up to the lip."), 8, true, 0, {
   {Action::Talk, 0, 2, 1, TEXT("Show Pip the clay from the bowls")},
   {Action::Sneak, 0, 0, 1, TEXT("Slip past the patrols to Copperhill's waystone")},
   {Action::Inspect, 0, 8, 1, TEXT("Search the raider camp for the missing watch")},
  }},
 // 2  Mara
 {TEXT("Six Names in Clay"), TEXT("I saw six shovels moving by torchlight. Get those men out. I'll keep the horses steady."),
  TEXT("All six came home. One's still digging at the table with his spoon."), 8, true, 1, {
   {Action::Hunt, 0, 1, 3, TEXT("Cut down three Copperhill raiders")},
   {Action::Signal, 0, 8, 1, TEXT("Light a flare above the pit for the watch")},
   {Action::Talk, 0, 3, 1, TEXT("Give Orla the count")},
  }},
 // 3  Mara
 {TEXT("Under the Millstone"), TEXT("They dug up a brass tongue as long as my cart. Each time it rings, Flintjaw comes to collect."),
  TEXT("I tipped all seven sacks at the bakehouse. Orla sat on the seventh and cried."), 8, true, 2, {
   {Action::Recover, 0, 8, 1, TEXT("Salvage the brass tongue from the pit")},
   {Action::Hunt, 0, 4, 1, TEXT("Bring down Flintjaw")},
   {Action::Choose, 0, 1, 1, TEXT("Seal it in the mill|Sink it in the race")},
  }},
 // 4  Pip
 {TEXT("The Gulls' Ransom"), TEXT("A gull took my best glass eye. I can manage the stall, but I've winked at the same widow five times."),
  TEXT("She sent a pie while you were gone. Think I'll leave the patch on a bit."), 2, false, -1, {
   {Action::Inspect, 0, 1, 1, TEXT("Look for white droppings on Mill Road")},
   {Action::Recover, 0, 5, 1, TEXT("Take Pip's glass eye from the watch roof")},
  }},
 // 5  Iris
 {TEXT("Spring Fever"), TEXT("There's blood in the well. Get me a clean sample before the dogs drink from it."),
  TEXT("Rust. I'll let the dogs drink. Tell the men to keep to ale till morning."), 4, false, -1, {
   {Action::Recover, 0, 0, 1, TEXT("Draw water beside the Copperhill waystone")},
   {Action::Deliver, 0, 3, 2, TEXT("Bring Iris two herbs for the test")},
  }},
 // 6  Rook
 {TEXT("A Red Trail"), TEXT("Brackenjaw scattered the miller's flock. His tusks have little scraps of blue wool on them."),
  TEXT("That blue wool came from a watch coat. I'll take the next count myself."), 5, false, -1, {
   {Action::Inspect, 0, 9, 1, TEXT("Follow the torn fleece through the pack's den")},
   {Action::Hunt, 0, 2, 1, TEXT("Bring down Brackenjaw")},
  }},
 // 7  Orla
 {TEXT("A Pinch of Salt"), TEXT("My last pot of rabbit went bad. The muleteers swear there's salt fit for curing up on Sunscar Mesa."),
  TEXT("Leave a pinch on the sill for the old cook. She still knocks when the pot boils dry."), 3, false, -1, {
   {Action::Talk, 2, 3, 1, TEXT("Ask Uma at Ochre Steps for curing salt")},
   {Action::Recover, 2, 2, 2, TEXT("Fill Orla's crock at the Salt Gardens")},
  }},
 // 8  Bram
 {TEXT("Soft Iron"), TEXT("A ploughshare came back with teeth marks. I want to know what it costs to shoe a wolf."),
  TEXT("Three teeth to an ingot. I'll put it on the bill."), 1, false, -1, {
   {Action::Hunt, 0, 0, 2, TEXT("Hunt two beasts in Copperhill for their teeth")},
   {Action::Deliver, 0, 1, 2, TEXT("Bring Bram two ore for a test cast")},
  }},
 // 9  Nell
 {TEXT("Hole in a Penny"), TEXT("A sailor drowned with a pierced penny on a cord. One just turned up under my counter."),
  TEXT("Jory's right. That's his bite mark. Pay the dead once and keep a receipt."), 0, false, -1, {
   {Action::Talk, 1, 6, 1, TEXT("Take the pierced coin to Jory at Foxhaven")},
   {Action::KeepWatch, 1, 6, 6, TEXT("Watch the tide for the sailor's boat")},
  }},
 // Emberwood
 // 0  Tobin
 {TEXT("A Barrel of Air"), TEXT("One of my barrels washed up at Foxhaven. Someone scratched a house into the staves. On the inside."),
  TEXT("Eight cuts. Eight pickers missing off Fenn's roll. The tallyman came early this year."), 8, true, -1, {
   {Action::Inspect, 1, 6, 1, TEXT("Check the barrel staves at Foxhaven")},
   {Action::Talk, 1, 0, 1, TEXT("Ask Fenn who packed the last cart")},
   {Action::Recover, 1, 1, 1, TEXT("Take a rubbing of the tally at Autumnrest")},
  }},
 // 1  Tobin
 {TEXT("Eight on the Rope"), TEXT("The levy used to take every seventh barrel. Now they count the hands that fill them. Follow the cart."),
  TEXT("A hollow bung, tied so you can pull it from inside. Smart lad, that Fenn."), 8, true, 0, {
   {Action::Inspect, 1, 2, 3, TEXT("Find the wheel ruts at Tanner Hollow")},
   {Action::Hunt, 1, 1, 3, TEXT("Break the cordon of three Emberwood raiders")},
   {Action::Recover, 1, 3, 1, TEXT("Take the knotted bung from Warden Barracks")},
  }},
 // 2  Tobin
 {TEXT("The Last Pressing"), TEXT("Eight casks ready. Eight people breathing through reeds. Briarback can hear them from the orchard."),
  TEXT("Eight barrels took the water. Eight voices sang the second verse from the far bank."), 8, true, 1, {
   {Action::Hunt, 1, 4, 1, TEXT("Kill Briarback in the Last Orchard")},
   {Action::KeepWatch, 1, 6, 5, TEXT("Wait for the tide to turn at Foxhaven")},
   {Action::Signal, 1, 6, 1, TEXT("Send Fenn the all-clear from Foxhaven")},
  }},
 // 3  Rusk
 {TEXT("A Shoe for a Boar"), TEXT("My good iron axle turned up in a dung heap. Ciderfang's wearing the wheel round his neck."),
  TEXT("Well, well. Turns out the beast had a taste for spokes. That rim will make a fine griddle."), 1, false, -1, {
   {Action::Talk, 1, 5, 1, TEXT("Get Old Ciderfang's trail from Ada Reed")},
   {Action::Hunt, 1, 2, 1, TEXT("Kill Old Ciderfang")},
   {Action::Recover, 1, 10, 1, TEXT("Pry the wheel rim free at the boar's lair")},
  }},
 // 4  Sella
 {TEXT("Feathers in the Flue"), TEXT("I found a black feather stuck to a child's slipper in the chimney. The slipper was still warm."),
  TEXT("The child went home barefoot with a nest full of eggs. Her da can buy me a new broom."), 3, false, -1, {
   {Action::Inspect, 1, 1, 1, TEXT("Search the flue at Autumnrest")},
   {Action::Talk, 1, 4, 1, TEXT("Ask Val to identify the feather")},
   {Action::KeepWatch, 1, 2, 4, TEXT("Listen for a child at Honeycut")},
  }},
 // 5  Val
 {TEXT("Honey for the Hurt"), TEXT("The press took a man's thumb. A smear of bitter honey will keep the flies off what's left."),
  TEXT("It'll heal crooked. He says that's fine. He only needs to hold a cup."), 4, false, -1, {
   {Action::Recover, 1, 2, 1, TEXT("Cut a comb of bitter honey at Honeycut")},
   {Action::Deliver, 1, 3, 2, TEXT("Give Val two herbs for a poultice")},
  }},
 // 6  Dill
 {TEXT("The Sweetest Helm"), TEXT("The tiller on my first skiff still smells of apple. A widow wants one just like it for her son's boat."),
  TEXT("See that little curl in the grain? Looks like the lad's ear."), 7, false, -1, {
   {Action::Inspect, 1, 4, 1, TEXT("Mark a straight bough in the Last Orchard")},
   {Action::Deliver, 1, 0, 3, TEXT("Deliver three logs to Dill at Foxhaven")},
  }},
 // 7  Ada Reed
 {TEXT("A Collar of Thorns"), TEXT("Redleaf wolves have strips of watch leather round their necks. Find out who's feeding them."),
  TEXT("The captain's seal on every buckle. Leave the collars here. I've got a dog to bury."), 5, false, -1, {
   {Action::Hunt, 1, 0, 4, TEXT("Cull four Emberwood beasts")},
   {Action::Inspect, 1, 2, 2, TEXT("Trace the leather scraps to Red Wolf Run")},
   {Action::Hunt, 1, 3, 1, TEXT("Defeat the Orchard Bailiff")},
  }},
 // 8  Jory
 {TEXT("The Belfry Debt"), TEXT("The bell keeper sends a bill for every ship we lose. This time he sent it before she sailed."),
  TEXT("Look at the wax. A perfect little thumbprint where the signature should be."), 6, false, -1, {
   {Action::Recover, 1, 5, 1, TEXT("Take the sailing list from Copper Belfry")},
   {Action::Talk, 1, 7, 1, TEXT("Check Dill's launch dates against the list")},
   {Action::Choose, 1, 6, 1, TEXT("Post the list on shore|Burn the list")},
  }},
 // 9  Nessa
 {TEXT("A Very Patient Mule"), TEXT("The mule earned a pension hauling apples. She'll take it in trail meals if you can get them past Sella."),
  TEXT("That crunch was the plate. I'll put it down as wear and tear."), 2, false, -1, {
   {Action::Talk, 1, 3, 1, TEXT("Ask Sella what a retired mule eats")},
   {Action::Deliver, 1, 6, 2, TEXT("Bring Nessa two trail meals")},
  }},
 // Sunscar Mesa
 // 0  Sura
 {TEXT("Two Empty Buckets"), TEXT("The rope came up stiff with salt. Find where the sweet water goes. I've got a town full of empty cups."),
  TEXT("Fresh above the break. The king's channel still runs deep enough to drown a horse."), 8, true, -1, {
   {Action::Recover, 2, 2, 4, TEXT("Take a scraping from the rope at Sandwell")},
   {Action::Inspect, 2, 2, 3, TEXT("Test the flow at the Broken Aqueduct")},
  }},
 // 1  Sura
 {TEXT("The Thirst Tax"), TEXT("Dagan made the sluice key. They paid him twice its weight in gold to forget the shape."),
  TEXT("He remembers. I caught him drawing it in the spilled ale with his thumb."), 8, true, 0, {
   {Action::Talk, 2, 2, 1, TEXT("Ask Kit for a stick of marking chalk")},
   {Action::Inspect, 2, 3, 1, TEXT("Rub the lock plate at Golden Bastion")},
   {Action::Deliver, 2, 8, 1, TEXT("Bring Sura one ingot for Dagan's key")},
  }},
 // 2  Sura
 {TEXT("Chalk and Bones"), TEXT("The tithe men watch the forge. Lay a false trail with what's left of that chalk."),
  TEXT("They followed it all the way up. Dagan had time to cut a spare."), 8, true, 1, {
   {Action::Sneak, 2, 1, 1, TEXT("Reach Ochre Steps without a tail")},
   {Action::Inspect, 2, 2, 1, TEXT("Lay a trail of chalk prints at Caravan Stop")},
   {Action::Signal, 2, 5, 1, TEXT("Draw the tithe men toward Sky Ladder")},
  }},
 // 3  Sura
 {TEXT("The Water Court"), TEXT("The Brass Tithe keeps the war writ nailed above his chair. I'd like a look at what we owe."),
  TEXT("'For one winter only.' Stamped in brass on a writ a hundred years old."), 8, true, 2, {
   {Action::Hunt, 2, 1, 4, TEXT("Defeat four Sunscar raiders")},
   {Action::Hunt, 2, 3, 1, TEXT("Cut down the Brass Tithe")},
   {Action::Recover, 2, 3, 1, TEXT("Take the water writ from Golden Bastion")},
  }},
 // 4  Sura
 {TEXT("A Cup for the Road"), TEXT("The Scourge salts every drop we turn aside. Once it's gone, open the gate. You decide who drinks first."),
  TEXT("Hear that? Water spilling over a bucket. I'd forgotten what a waste it was."), 8, true, 3, {
   {Action::Hunt, 2, 4, 1, TEXT("Fell the Scourge of Salt at the Throne of Glass")},
   {Action::Choose, 2, 2, 3, TEXT("Fill the cistern first|Water the mules first")},
   {Action::KeepWatch, 2, 2, 5, TEXT("Watch for water at Caravan Stop")},
  }},
 // 5  Kavi
 {TEXT("The Red Jar"), TEXT("I put dye salt in the kitchen by mistake. If Uma hasn't served the stew, we've got a chance."),
  TEXT("You've saved the town a week of red teeth. I'll tell her the ladle rusted."), 4, false, -1, {
   {Action::Talk, 2, 3, 1, TEXT("Stop Uma serving the stew")},
   {Action::Recover, 2, 2, 2, TEXT("Gather white salt at the Salt Gardens")},
  }},
 // 6  Maro
 {TEXT("The Last Toll"), TEXT("There's a drowned road off the Sun Quay. At low tide you can walk six paces on it before the bells start."),
  TEXT("A toll coin with my grandfather's face. He was a ferryman. Couldn't swim a stroke."), 6, false, -1, {
   {Action::KeepWatch, 2, 6, 6, TEXT("Listen for toll bells at Sun Quay")},
   {Action::Recover, 2, 6, 1, TEXT("Pry a toll coin from the stones at Sun Quay")},
  }},
 // 7  Illa
 {TEXT("A Sail of Snow"), TEXT("Nim in Cairnsend promised me a sack of snow for a sail. I'll take the sack either way."),
  TEXT("Empty, as I thought. Stitched with a sailor's knot, though. He had help."), 7, false, -1, {
   {Action::Talk, 3, 2, 1, TEXT("Collect Nim's sack in Cairnsend")},
   {Action::Inspect, 3, 6, 1, TEXT("Look for the missing seam at Frosthaven")},
   {Action::Deliver, 2, 9, 1, TEXT("Bring Illa one cord to patch the sack")},
  }},
 // 8  Lale
 {TEXT("The Mule's Share"), TEXT("Every trip we lose a pack animal to Kesh. The last one came home alone, still dragging the driver's boots."),
  TEXT("Keep the left one. The right goes on the cairn so he can find his way out."), 0, false, -1, {
   {Action::Inspect, 2, 2, 1, TEXT("Search for tracks at Caravan Stop")},
   {Action::Hunt, 2, 2, 1, TEXT("Hunt Kesh the Sundrinker")},
   {Action::Signal, 2, 10, 1, TEXT("Mark the driver's grave at Kesh's lair")},
  }},
 // 9  Safi
 {TEXT("Black Noon"), TEXT("A shadow passed over the caravan at midday. It had fingers. Find the high ground before it comes again."),
  TEXT("Five cuts in a roof of glass. From up there the whole mesa must look like a palm."), 5, false, -1, {
   {Action::KeepWatch, 2, 5, 7, TEXT("Observe the sky from Sky Ladder")},
   {Action::Inspect, 2, 4, 1, TEXT("Read the cracks at the Throne of Glass")},
   {Action::Hunt, 2, 4, 1, TEXT("Defeat the Scourge of Salt")},
  }},
 // Rimewatch
 // 0  Hal
 {TEXT("The Empty Sledge"), TEXT("My brother took twelve coats up the pass for the levy. The dogs came back with a single glove."),
  TEXT("Blue wool where the finger ought to be. That's his. I tied the knot myself."), 8, true, -1, {
   {Action::Talk, 3, 6, 1, TEXT("Ask Olvi when the sledge left Frosthaven")},
   {Action::Inspect, 3, 2, 2, TEXT("Follow the runner marks at Frostfall")},
   {Action::Recover, 3, 2, 3, TEXT("Find the other glove in White Pass")},
  }},
 // 1  Hal
 {TEXT("A Fourth Note"), TEXT("Three notes tell me to haul the rope in. Something on the ridge adds a fourth. The dogs follow it."),
  TEXT("A muster call. Bryn's gran heard it the night they took her brothers to war."), 8, true, 0, {
   {Action::KeepWatch, 3, 5, 7, TEXT("Count the whistles at the Bells of Winter")},
   {Action::Talk, 3, 3, 1, TEXT("Hum the fourth note for Bryn")},
  }},
 // 2  Hal
 {TEXT("The Ice Below"), TEXT("The line goes down into the Blue Cut. There's a little shaft for listening. Put an ear to the lid."),
  TEXT("Three knocks. That's my brother asking for a lift."), 8, true, 1, {
   {Action::Hunt, 3, 0, 3, TEXT("Drive off three beasts in Rimewatch")},
   {Action::Inspect, 3, 2, 1, TEXT("Uncover the listening shaft at the Blue Cut")},
   {Action::KeepWatch, 3, 2, 5, TEXT("Listen for knocks at the Blue Cut")},
  }},
 // 3  Hal
 {TEXT("Twelve Coats Down"), TEXT("The Jarl's got our winch. Hailbringer freezes the line every time I get a turn on the drum."),
  TEXT("Hauled my brother up in all twelve coats. Had to peel him like an onion."), 8, true, 2, {
   {Action::Hunt, 3, 3, 1, TEXT("Defeat the Jarl of Splinters at Avalanche Keep")},
   {Action::Hunt, 3, 4, 1, TEXT("Bring down Hailbringer at the Crown of Ice")},
   {Action::Signal, 3, 2, 1, TEXT("Call the rescue crew to the Blue Cut")},
  }},
 // 4  Skeld
 {TEXT("Below the Black Stripe"), TEXT("If the ice climbs above that stripe, the hull's done for. Wreckage from Cold Lantern washed in today."),
  TEXT("Rime on the inside of the plank. She froze from the hold out."), 7, false, -1, {
   {Action::Inspect, 3, 6, 1, TEXT("Measure the ice line at Frosthaven")},
   {Action::Recover, 3, 6, 1, TEXT("Salvage a painted plank at Frosthaven")},
  }},
 // 5  Eira
 {TEXT("Four Warm Feet"), TEXT("A courier came in with both feet black. He wants his dogs seen to first. Bring me something for their paws."),
  TEXT("They've been asleep on his chest for an hour. He's breathing easier too."), 4, false, -1, {
   {Action::Talk, 3, 1, 1, TEXT("Ask Edla for her winter pattern")},
   {Action::Deliver, 3, 4, 4, TEXT("Deliver four hides to Eira for paw wraps")},
  }},
 // 6  Nim
 {TEXT("The Coin Under the Ice"), TEXT("A good silver piece slid under the ice in front of my shop. There's a face down there that follows it."),
  TEXT("He stopped watching me at last. The inn can put your supper on my slate."), 2, false, -1, {
   {Action::Sneak, 3, 1, 1, TEXT("Reach Cairnsend unnoticed")},
   {Action::Inspect, 3, 1, 1, TEXT("Scrape the ice clear outside Nim's shop")},
   {Action::Choose, 3, 1, 1, TEXT("Lift out the silver|Press it into his palm")},
  }},
 // 7  Olvi
 {TEXT("Wake the Wharf"), TEXT("We used to bang pots to scare off the wolves. Rimehowl comes running when he hears a pan."),
  TEXT("The night watch boiled water today. It's the first hot wash they've had since the freeze."), 6, false, -1, {
   {Action::Hunt, 3, 2, 1, TEXT("Kill Rimehowl")},
   {Action::Signal, 3, 6, 1, TEXT("Send Frosthaven the signal to light its stoves")},
  }},
 // 8  Bryn
 {TEXT("For a Missing Sleeve"), TEXT("The dog ate a guest's sleeve again. He's a smith from Emberwood. Says he'll take payment in apples."),
  TEXT("Rusk charged us a whole barrel for one sleeve? It had better have been his good arm."), 3, false, -1, {
   {Action::Recover, 1, 1, 1, TEXT("Collect a barrel of windfalls in Autumnrest")},
   {Action::Talk, 1, 1, 1, TEXT("Settle the sleeve debt with Rusk")},
  }},
 // 9  Yrsa
 {TEXT("When the Snow Stands Up"), TEXT("The sentries at Long Winter saw a line of men walking against the wind. They left no tracks."),
  TEXT("Each man was an empty coat held upright by the hail. I knew some by the stitching."), 5, false, -1, {
   {Action::Inspect, 3, 2, 4, TEXT("Examine the snow at Long Winter")},
   {Action::Hunt, 3, 1, 3, TEXT("Scatter three Rimewatch raiders")},
   {Action::Hunt, 3, 4, 1, TEXT("Bring down Hailbringer")},
  }},
 // Verdant Deep
 // 0  Elspeth
 {TEXT("The Road That Grew Back"), TEXT("I cleared the road to the churchyard yesterday. Today I cut a finger bone out of a branch."),
  TEXT("Oli scraped it clean. A wedding band under the bark. I buried that hand in spring."), 8, true, -1, {
   {Action::Inspect, 4, 2, 1, TEXT("Check the cut stumps in Pollen Grove")},
   {Action::Recover, 4, 2, 3, TEXT("Break a sample from the roots at Rootwell")},
   {Action::Talk, 4, 4, 1, TEXT("Let Oli examine the bark")},
  }},
 // 1  Elspeth
 {TEXT("Carved in Green"), TEXT("Every seventh grave has a little crown on it. Nine of them went missing between dusk and first light."),
  TEXT("Nine trees, nine names. The king still calls his footmen up at dawn."), 8, true, 0, {
   {Action::KeepWatch, 4, 5, 5, TEXT("Watch which way the Lantern Caps turn")},
   {Action::Inspect, 4, 3, 1, TEXT("Read the nine stones at the Grove of Stone")},
   {Action::Hunt, 4, 3, 1, TEXT("Stop the Rootbinder at the Grove of Stone")},
  }},
 // 2  Elspeth
 {TEXT("A Place to Lie"), TEXT("The graves are walking to the Green Cathedral. I promised those families a patch of ground that stays put."),
  TEXT("I left my tea on a stump at dawn. At dusk it was still there. Stone cold."), 8, true, 1, {
   {Action::Hunt, 4, 4, 1, TEXT("Fell the Walking Grove at the Green Cathedral")},
   {Action::Choose, 4, 4, 1, TEXT("Cut the rings free|Carve names in the roots")},
   {Action::Signal, 4, 4, 1, TEXT("Mark the burial ground at the Green Cathedral")},
  }},
 // 3  Fio
 {TEXT("Unmoored"), TEXT("My kitchen garden slipped its moorings. The cook's threatening to swim after his onions."),
  TEXT("That's my line. And that's a bite mark. You'll excuse me if I leave the cook ashore."), 6, false, -1, {
   {Action::Inspect, 4, 6, 1, TEXT("Check the severed mooring at Lilyport")},
   {Action::Recover, 4, 6, 1, TEXT("Snag the trailing line from the Lilyport jetty")},
   {Action::Deliver, 4, 9, 2, TEXT("Give Fio two cord for the raft")},
  }},
 // 4  Ansel
 {TEXT("The Lodger"), TEXT("A frog keeps sleeping in the warmest boot by my hearth. Last night it spat out a brass room key."),
  TEXT("Marta wants the key back? She can come and fetch it. She still owes me for the boot."), 3, false, -1, {
   {Action::Recover, 4, 1, 1, TEXT("Fish the key out of a boot at Fernlight")},
   {Action::Talk, 5, 3, 1, TEXT("Show the key to Marta at Starwell")},
  }},
 // 5  Pella
 {TEXT("A Bell for the Deer"), TEXT("Every evening the deer ring my bell for scraps. Today one came in with thorny twine round its throat."),
  TEXT("A snare that knits itself shut. I'll bring the bell indoors for a while."), 0, false, -1, {
   {Action::Sneak, 4, 1, 1, TEXT("Slip into Fernlight without alarming the herd")},
   {Action::Inspect, 4, 2, 2, TEXT("Cut a growing snare at Orchid Den")},
   {Action::Hunt, 4, 2, 1, TEXT("Track down the Thornback King")},
  }},
 // 6  Oli
 {TEXT("Blue on the Crust"), TEXT("Ansel's bread has blue flecks. He's picked the wrong flower again. Find a live one before he bakes tomorrow."),
  TEXT("Sporefen caps. The heat makes them hatch. I'll tell Ansel to serve porridge."), 4, false, -1, {
   {Action::Talk, 4, 3, 1, TEXT("Ask Ansel where he gathered the flowers")},
   {Action::Recover, 4, 2, 4, TEXT("Trap a blue bloom in Sporefen")},
   {Action::KeepWatch, 4, 1, 5, TEXT("Watch the petals open in Fernlight")},
  }},
 // 7  Udo
 {TEXT("Gum and Gunwales"), TEXT("I used to chew the gum that keeps our seams dry. These days I need a pestle. Ask Moss."),
  TEXT("Moss made it a set of little teeth. I should have known he'd remember."), 7, false, -1, {
   {Action::Talk, 4, 1, 1, TEXT("Commission a pestle from Moss")},
   {Action::Deliver, 4, 8, 1, TEXT("Bring Udo an ingot to cover the work")},
  }},
 // 8  Nori
 {TEXT("One Last Clutch"), TEXT("The wrens in my basket won't fly while those scouts are about. Their little beaks follow every arrow."),
  TEXT("Three flew straight out. The fourth's on your shoulder. Walk slowly."), 2, false, -1, {
   {Action::Hunt, 4, 1, 4, TEXT("Defeat four Verdant Deep raiders")},
   {Action::KeepWatch, 4, 1, 6, TEXT("Keep watch over the nest at Fernlight")},
  }},
 // 9  Oli
 {TEXT("Salt for the Wound"), TEXT("A road hand cut his thumb and a little vine grew out of it. Kavi sent word about a red salt."),
  TEXT("The vine came out whole. There was a tiny white bud at the end of it."), 4, false, -1, {
   {Action::Talk, 2, 4, 1, TEXT("Ask Kavi in Ochre Steps about red salt")},
   {Action::Recover, 2, 2, 2, TEXT("Chip a red crystal from the Salt Gardens")},
   {Action::Deliver, 4, 3, 2, TEXT("Give Oli two herbs for the dressing")},
  }},
 // Nightglass
 // 0  Oren
 {TEXT("Twice the Change"), TEXT("I lit the way for two sailors collecting the same wage. One took the road. The other went down the well."),
  TEXT("One pay chit, two names. The bottom one shows through when you hold it to a flame."), 8, true, -1, {
   {Action::Recover, 5, 1, 1, TEXT("Hook a pay chit out of Starwell")},
   {Action::Inspect, 5, 2, 2, TEXT("Compare its seal to the toll mark at Prism Ford")},
  }},
 // 1  Oren
 {TEXT("A Blind Man's Mark"), TEXT("Hobb cut three nicks in Marta's seal so she could stamp a sailor's papers in the dark. Count them now."),
  TEXT("Three in the wax, four in her hand. That fourth one's a keyhole."), 8, true, 0, {
   {Action::Talk, 5, 3, 1, TEXT("Ask Marta to open her hand")},
   {Action::Sneak, 5, 5, 1, TEXT("Reach the Orbits without being followed")},
   {Action::KeepWatch, 5, 5, 6, TEXT("Watch the shadow of the fourth mark")},
  }},
 // 2  Oren
 {TEXT("A Berth for No One"), TEXT("Two flashes mean a safe berth. Last night three boats answered from the bottom of the wharf."),
  TEXT("The lights spell out the names of the drowned. Marta's got rooms for every one of them."), 8, true, 1, {
   {Action::Recover, 5, 2, 3, TEXT("Recover a dry lamp in Violet Vale")},
   {Action::Signal, 5, 6, 1, TEXT("Send the first flash from Night Wharf")},
   {Action::Signal, 5, 6, 1, TEXT("Flash again to guide the drowned boats")},
  }},
 // 3  Oren
 {TEXT("The Room Behind the Wall"), TEXT("The Hollow Crown keeps the drowned on the war roll. The book's in a room behind Marta's wall."),
  TEXT("I lit the lamps at dusk. A single boat came in. Her crew walked home."), 8, true, 2, {
   {Action::Hunt, 5, 3, 1, TEXT("Kill the Mirror Castellan for the key")},
   {Action::Hunt, 5, 4, 1, TEXT("Shatter the Hollow Crown at the Ninth Moon")},
   {Action::Choose, 5, 1, 1, TEXT("Open the hidden room|Snap the key off inside")},
  }},
 // 4  Siv
 {TEXT("Looking for a Shadow"), TEXT("One of my customers has no shadow. They say a sharp light will scare it out of hiding."),
  TEXT("There it is. A bit short for a man that tall. Still, the boots fit."), 2, false, -1, {
   {Action::Talk, 5, 4, 1, TEXT("Borrow a bottle of light from Aven")},
   {Action::Inspect, 5, 2, 1, TEXT("Look for a loose shadow in Witchwood")},
   {Action::Signal, 5, 2, 1, TEXT("Burn a bright flare in Witchwood")},
  }},
 // 5  Aven
 {TEXT("The Wrong Way Up"), TEXT("I set down a bottle of starlight and it fell up. There's a beast out there swallowing the stars."),
  TEXT("What a lovely dark. I could fill a hundred bottles with this."), 4, false, -1, {
   {Action::KeepWatch, 5, 5, 8, TEXT("Watch a star fall at the Orbits")},
   {Action::Hunt, 5, 2, 1, TEXT("Defeat Vesper of Nine Moons")},
  }},
 // 6  Besso
 {TEXT("Warm Wood"), TEXT("Timber washed in from Mirror Atoll. Still warm. Skeld puts a stripe on every hull he makes. Look for it."),
  TEXT("He carved that stripe on his first launch. His da said the boat was still on the stocks."), 7, false, -1, {
   {Action::Inspect, 5, 6, 1, TEXT("Find the black stripe in the Night Wharf driftwood")},
   {Action::Recover, 5, 6, 1, TEXT("Saw out the keel mark at Night Wharf")},
   {Action::Talk, 3, 7, 1, TEXT("Show the mark to Skeld at Frosthaven")},
  }},
 // 7  Hobb
 {TEXT("Supper for Two"), TEXT("Marta sends a bowl over every evening. Last night someone sent it back clean while I was still working."),
  TEXT("She sat right here till the spoon stopped moving on its own. Left me the heel of the loaf."), 1, false, -1, {
   {Action::Deliver, 5, 6, 2, TEXT("Set aside two trail meals for Hobb")},
   {Action::Talk, 5, 3, 1, TEXT("Invite Marta across to the forge")},
   {Action::KeepWatch, 5, 1, 5, TEXT("Sit out the supper hour at Starwell")},
  }},
 // 8  Ivo Dusk
 {TEXT("A Crown of Borrowed Faces"), TEXT("The guard at Hushed Keep wears his brother's face. His brother died with the crown on. Check the grave."),
  TEXT("It took a while for my own face to come back. I've grown old."), 5, false, -1, {
   {Action::Inspect, 5, 2, 4, TEXT("Read the headstone at Hushed Keep")},
   {Action::Hunt, 5, 1, 5, TEXT("Rout five Nightglass raiders")},
   {Action::Hunt, 5, 4, 1, TEXT("Shatter the Hollow Crown")},
  }},
 // 9  Mira
 {TEXT("Lantern Tax"), TEXT("Boatmen owe a lantern for each soul they ferry. A woman paid me in empty jars. One still hums."),
  TEXT("Aven put a wick in the mouth of the jar. It sings when the wind comes off the sea."), 6, false, -1, {
   {Action::Sneak, 5, 6, 1, TEXT("Reach Night Wharf unseen with the jars")},
   {Action::Talk, 5, 4, 1, TEXT("Bring the singing jar to Aven")},
  }},
 // The Cinder Throne
 // 0  Maud
 {TEXT("One Mast Too Many"), TEXT("I draw up the pay at Black Anchorage. There's a ship on my books I can't see from the window."),
  TEXT("The Widow Bell. We broke her up for firewood nine years ago. Her men still draw pay."), 8, true, -1, {
   {Action::KeepWatch, 6, 6, 7, TEXT("Count the masts at Black Anchorage")},
   {Action::Recover, 6, 6, 1, TEXT("Recover the harbour book from the tar box")},
   {Action::Talk, 6, 0, 1, TEXT("Ask Cora to check the last payment")},
  }},
 // 1  Maud
 {TEXT("The Widow's Cargo"), TEXT("The Widow's last cargo was a hundredweight of chain for the war. The forge still bills us for repairs."),
  TEXT("Every seventh link bears a deckhand's name. My father's here. I signed for his burial."), 8, true, 0, {
   {Action::Inspect, 6, 2, 1, TEXT("Follow the cart ruts on Soot Road")},
   {Action::Hunt, 6, 1, 4, TEXT("Clear four raiders from the Cinder Throne")},
   {Action::Recover, 6, 2, 2, TEXT("Pull a chain link from the Quiet Forge")},
  }},
 // 2  Maud
 {TEXT("A Name in Hot Iron"), TEXT("Enna found the same names in a length of old keel. Warm the iron. See if the timber answers."),
  TEXT("I heard him. Same three taps he used to give the door when he came off watch."), 8, true, 1, {
   {Action::Talk, 6, 7, 1, TEXT("Have Enna read the names in the keel")},
   {Action::Signal, 6, 5, 1, TEXT("Heat the link in a flare at the Ribs of the Titan")},
   {Action::KeepWatch, 6, 5, 6, TEXT("Listen for an answer at the Ribs of the Titan")},
  }},
 // 3  Maud
 {TEXT("A Ship of Charcoal"), TEXT("Enna can give the crew a hull of their own. The Oathbreaker has the one tool that'll cut that keel."),
  TEXT("I went to see her launched. When the tide picked her up I felt the chain go slack."), 8, true, 2, {
   {Action::Hunt, 6, 3, 1, TEXT("Defeat the Oathbreaker")},
   {Action::Recover, 6, 3, 1, TEXT("Find the royal adze at Ember Crown")},
   {Action::Deliver, 6, 0, 3, TEXT("Bring Maud three logs for Enna's ship")},
  }},
 // 4  Maud
 {TEXT("The Unpaid Crew"), TEXT("'For one winter only.' The Ashen Sovereign still collects. Burn the writ. I'll settle the wages."),
  TEXT("I closed the levy book. Seven loaves came from Copperhill today. We ate all seven."), 8, true, 3, {
   {Action::Hunt, 6, 4, 1, TEXT("Slay the Ashen Sovereign")},
   {Action::Signal, 6, 4, 1, TEXT("Burn the war writ in the Furnace of Kings")},
   {Action::Choose, 6, 6, 1, TEXT("Send the crew home|Give them the open sea")},
  }},
 // 5  Ysol
 {TEXT("Under the Hearth"), TEXT("Bread's been going missing from beneath my hearth. Whatever's down there leaves a little stone in its place."),
  TEXT("A stone for a loaf. That's better pay than I ever got from the king."), 3, false, -1, {
   {Action::Recover, 6, 1, 1, TEXT("Lift the smooth stone at Coalheart")},
   {Action::Talk, 6, 1, 1, TEXT("Ask Orrin whose mark is on it")},
  }},
 // 6  Wren
 {TEXT("Wind Written in Ash"), TEXT("Hang a wet sheet where the wind comes through. If it comes back yellow, get the children indoors."),
  TEXT("Soot and salt. They'll have one more day to play in the open."), 4, false, -1, {
   {Action::Inspect, 6, 2, 3, TEXT("Hang a wet sheet at Ashfang")},
   {Action::KeepWatch, 6, 1, 4, TEXT("Check the wind at Coalheart")},
   {Action::Recover, 6, 2, 3, TEXT("Fold up the stained sheet at Ashfang")},
  }},
 // 7  Tansy
 {TEXT("The Coldest Lunch"), TEXT("A smith offered me a silver crown for a meal he can eat with his gloves on. Ask Orla for her old trick."),
  TEXT("A folded corner! I spent two days stitching little handles on the pies."), 2, false, -1, {
   {Action::Talk, 0, 3, 1, TEXT("Learn Orla's wrapping trick on Mill Road")},
   {Action::Deliver, 6, 6, 2, TEXT("Deliver two trail meals to Tansy")},
  }},
 // 8  Wren
 {TEXT("What the Beast Drank"), TEXT("The trough was full of glass this morning. A line of smoking hoofprints leads away from it."),
  TEXT("The water's running clear. Let it cool before you put a hand in."), 4, false, -1, {
   {Action::Inspect, 6, 2, 4, TEXT("Examine the trough at Crucible")},
   {Action::Hunt, 6, 0, 3, TEXT("Hunt three beasts in the Cinder Throne")},
   {Action::Hunt, 6, 2, 1, TEXT("Kill Cindermaw the Unquenched")},
  }},
 // 9  Enna
 {TEXT("The Last Dry Match"), TEXT("A boat sits off Furnace Reef with a child aboard. Keep the wreckers off your trail. I've one dry match left."),
  TEXT("The lad came ashore with a little boat in his pocket. Carved the whole thing with his teeth."), 7, false, -1, {
   {Action::Sneak, 6, 6, 1, TEXT("Slip past the wreckers to Black Anchorage")},
   {Action::Signal, 6, 6, 1, TEXT("Light a rescue flare above Black Anchorage")},
   {Action::Talk, 6, 6, 1, TEXT("Ask Perrin to send out a boat")},
  }},
};
