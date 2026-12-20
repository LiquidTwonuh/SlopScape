// Same save IDs as RegionQuests.inl. The giver has one direction for each
// active step and a hand-in question. For Talk steps the other resident
// gives their own answer as soon as the player asks them in person.
struct FQuestVoice {
 const TCHAR* Step[3];
 const TCHAR* Return;
 const TCHAR* Witness=nullptr;
};
constexpr FQuestVoice QuestVoices[]={
 // 0  The Split Bell
 {{TEXT("West watch, up by the roof. Stand still for five breaths. You'll hear a second, thinner peal."),
   TEXT("That's their call to load up. Look under the watch roof for sacks sewn shut with red thread.")},
  TEXT("Smell that? The baker's firing up again. Set them down here. Let's count.")},
 // 1  A Table for Twelve
 {{TEXT("Pip sells crocks on Mill Road. He can tell you where a handful of clay came from by the taste."),
   TEXT("If the patrols see you near the waystone, they'll warn the men who took the watch."),
   TEXT("Find where the raiders dug that pit. A pair of boots, a broken buckle, anything we can show Orla.")},
  TEXT("You've got that clay up to your knees. How far down did they dig?"),
  TEXT("Wet it a bit. See the red streak? Comes from the raider pit. Slip past the waystone before they spot you.")},
 // 2  Six Names in Clay
 {{TEXT("Three of the raiders hold the road. I need it clear long enough to turn the team around."),
   TEXT("The men in the pit won't know us in the dark. Fire a light above the camp."),
   TEXT("Orla's counting heads at the inn. Tell her how many bowls to fill.")},
  TEXT("Orla sent over a pot of broth. Did she have enough to go round?"),
  TEXT("Six? Sit down a minute. You'll have to tell Mara. I can't get up off this stool.")},
 // 3  Under the Millstone
 {{TEXT("Go back to the raiders' pit. Fish that brass tongue out before they hang it up again."),
   TEXT("We can't get it past Flintjaw. Bring him down and I'll get the cart up to the mill."),
   TEXT("At Mill Road, seal the brass under the stones or let the millrace take it. You're the last to touch it.")},
  TEXT("The wheel's turning. Listen. Can you hear a bell in it?")},
 // 4  The Gulls' Ransom
 {{TEXT("Start on Mill Road. You'll know the right gull by the state of the cobbles."),
   TEXT("Try the roof at West watch. Mind you take the blue one. The green one's a marble.")},
  TEXT("That's my good side you've got there. Hold it up to the light.")},
 // 5  Spring Fever
 {{TEXT("Look beside the waystone. Hold the bottle low or you'll get a mouthful of pond skaters."),
   TEXT("Two stems from the herb beds, roots and all. They'll turn black if there's blood in that water.")},
  TEXT("Good, both roots intact. Hold the bottle steady while I crush these.")},
 // 6  A Red Trail
 {{TEXT("Look through the pack's den for a scrap of fleece. I want to see which way he dragged the sheep."),
   TEXT("Follow that wool to Brackenjaw. If he bolts, keep clear of the tusks.")},
  TEXT("Let me have a look at that wool. Turn the seam out for me.")},
 // 7  A Pinch of Salt
 {{TEXT("Uma keeps the inn at Ochre Steps. Take my crock with you. She'll know the size."),
   TEXT("Down to the Salt Gardens with that crock. Take the fine white stuff. I can get grit here.")},
  TEXT("That ought to keep a rabbit till winter. Did Uma remember who taught her?"),
  TEXT("Orla still using that cracked thing? Try the white beds in the Salt Gardens. Keep the rim dry.")},
 // 8  Soft Iron
 {{TEXT("Two sets of teeth from the local beasts. I want to lay them against the marks in the iron."),
   TEXT("Dig out two lumps of ore and bring them here. I'll melt them down and take a cast.")},
  TEXT("Set the ore on the burn mark. Keep your hands back while I pour.")},
 // 9  Hole in a Penny
 {{TEXT("Take the coin to Jory at Foxhaven in Emberwood. He paid the crew of that boat himself."),
   TEXT("Wait out a turn of the tide at Foxhaven. If that boat's coming in, you'll see it then.")},
  TEXT("Did he turn his head at the sound of the coin? He used to do that."),
  TEXT("See the nick? He bit every coin I gave him. Watch the tide here at Foxhaven. He still comes for his pay.")},
 // 10  A Barrel of Air
 {{TEXT("The cask is down at Foxhaven. Count the little cuts beside the door of that house."),
   TEXT("Fenn keeps the exchange in Autumnrest. Ask him who loaded the cart before the tide came in."),
   TEXT("Go over the tally marks in Autumnrest with a scrap of charcoal. Leave the board where it is.")},
  TEXT("Spread the rubbing out. There's a name under each of those cuts."),
  TEXT("I packed it. Eight empty casks and they charged me by the head. Take a rubbing of the tally here in town.")},
 // 11  Eight on the Rope
 {{TEXT("A wheel shed its iron rim at Tanner Hollow. Find the bare rut and you'll find the cart."),
   TEXT("Three raiders have the road sewn up. Open a gap before the cart gets to the barracks."),
   TEXT("There's a bung tied to the cart at Warden Barracks. Bring it here. I need to see how it's bored.")},
  TEXT("Look at that knot. You could undo it with your teeth.")},
 // 12  The Last Pressing
 {{TEXT("Briarback's in the Last Orchard. Put him down before the pickers come within earshot."),
   TEXT("Go down to Foxhaven and give the tide time to turn. These casks won't float against it."),
   TEXT("One flare over Foxhaven. Fenn will roll the barrels off the bank as soon as he sees it.")},
  TEXT("Quiet, now. There's a song they sing when the pressing's over. Can you hear?")},
 // 13  A Shoe for a Boar
 {{TEXT("Ada Reed knows the old boar's runs. Ask her where to stand when he comes through."),
   TEXT("Cut down Old Ciderfang before he breaks the rim on a tree."),
   TEXT("Pry the iron loose at his lair. Bent's fine. I can put it right with a hammer.")},
  TEXT("Set the rim up on its edge. I want to see what he did to my spokes."),
  TEXT("From Autumnrest, follow the broken spokes. Brace yourself when you hear the wheel knocking.")},
 // 14  Feathers in the Flue
 {{TEXT("Where the hearth draws in Autumnrest, reach up the flue. See if the other slipper's there."),
   TEXT("Show that feather to Val at the apothecary. She knows which birds will steal a shoe."),
   TEXT("Go to Honeycut and keep still. Listen for my little sweep. She whistles when she's scared.")},
  TEXT("She turned up covered in soot. Was there anything else up that tree?"),
  TEXT("That's a rook's. They nest at Honeycut. Keep quiet under the trees. She might answer them.")},
 // 15  Honey for the Hurt
 {{TEXT("Cut me a dark comb from Honeycut. The pale ones are full of wax this time of year."),
   TEXT("I need two fresh herbs to mix with the honey. Try the herb beds.")},
  TEXT("Those will do. Pass me the comb and keep his hand flat on the board.")},
 // 16  The Sweetest Helm
 {{TEXT("Find a straight bough at the Last Orchard. Mark the side that faces the sun."),
   TEXT("Cut three logs and bring them to my bench at Foxhaven. I'll keep the grain running the right way.")},
  TEXT("Give me the straightest of the three. She's asked me to leave the bark on the grip.")},
 // 17  A Collar of Thorns
 {{TEXT("Bring down four of the beasts out here. I'll wager they've all got the same buckle."),
   TEXT("Follow the scraps back to Red Wolf Run. Someone's been cutting collars out there."),
   TEXT("The Orchard Bailiff keeps the pack. See to him before he gets another litter trained.")},
  TEXT("Lay the buckles out in a row. I know that stamp.")},
 // 18  The Belfry Debt
 {{TEXT("Climb to Copper Belfry. The keeper pins his sailing list where he can see the ships go by."),
   TEXT("Dill builds the boats at Foxhaven. Ask him which of those hulls has even touched water."),
   TEXT("Make the list public or burn it here on shore. If the keeper asks, I never saw it.")},
  TEXT("Word's gone round the wharf. Let me see the seal you broke."),
  TEXT("Two launched, one on the blocks. The last one's still a tree. What you do with that list is up to you.")},
 // 19  A Very Patient Mule
 {{TEXT("Try Sella at the inn. You can leave out the part about the pension."),
   TEXT("Two meals will do. A fish cooked at the inn makes a pair. Keep the plates out of reach.")},
  TEXT("Put both meals on the ground. And stand well clear of the crockery."),
  TEXT("Two trail meals. Here, I'll cook a fish for you if you've one to spare. Tell Nessa I want my plates back.")},
 // 20  Two Empty Buckets
 {{TEXT("Scrape the rope at Sandwell. The height of the salt crust will tell us when the water turned."),
   TEXT("At the Broken Aqueduct, see if there's still fresh water on the high side of the break.")},
  TEXT("I can smell it on your sleeve. Did you find a place where the water runs clear?")},
 // 21  The Thirst Tax
 {{TEXT("Kit keeps chalk at the goods stall in Ochre Steps. Bring a piece big enough to cover a lock."),
   TEXT("Rub the plate at Golden Bastion. Dagan could file a key blind if he had the outline."),
   TEXT("Bring me an ingot from the forge. Two lumps of ore should give us enough iron.")},
  TEXT("One ingot. Lovely. Can you hold it still while I trace the teeth?"),
  TEXT("Take the broad end to the lock at Golden Bastion. Press the paper flat first or you'll miss the last tooth.")},
 // 22  Chalk and Bones
 {{TEXT("Lose the men behind you before you reach Ochre Steps. They know every door in town."),
   TEXT("Leave the prints at Caravan Stop. Make them look heavy, like a man carrying a safe."),
   TEXT("A flare at Sky Ladder ought to bring every last one of them up there.")},
  TEXT("Can you see them on the ridge? Give Dagan a moment to cool the steel.")},
 // 23  The Water Court
 {{TEXT("Four raiders take turns collecting the toll. We'll never get near the chair while they live."),
   TEXT("The Brass Tithe wears the war seal at his throat. Put him down before he stamps another writ."),
   TEXT("Get up to Golden Bastion and prise that writ off the wall. Keep the date intact.")},
  TEXT("I can make out the seal. Read the little line at the bottom for me.")},
 // 24  A Cup for the Road
 {{TEXT("Track the Scourge to the Throne of Glass. The sluice teeth are already white with salt."),
   TEXT("At the Broken Aqueduct, fill the town cistern or let the thirsty mules drink their fill."),
   TEXT("Wait beside the trough at Caravan Stop. I need to know how far the water went.")},
  TEXT("Your boots are soaked. Tell me you didn't have to go in after a mule.")},
 // 25  The Red Jar
 {{TEXT("Run to the inn at Ochre Steps. If Uma's got a bowl in her hand, take it off her."),
   TEXT("Fetch clean white salt from the Salt Gardens. Uma won't let me near her kitchen.")},
  TEXT("Put a pinch on my tongue. Good. It comes off when I lick my teeth."),
  TEXT("That scoundrel! I'll strain the broth. You get white salt from the Salt Gardens. White, mind.")},
 // 26  The Last Toll
 {{TEXT("Stay at Sun Quay until the water draws back. Count the chimes. The last one's right underfoot."),
   TEXT("See where the sound came from? There's a slot in the paving. Work a coin out with a knife.")},
  TEXT("A profile, is it? Rub the salt out of that little crease under the chin.")},
 // 27  A Sail of Snow
 {{TEXT("Look for Nim at the goods counter in Cairnsend. Remind him I sent him a whole sail for this."),
   TEXT("Check the wharf at Frosthaven. A loose seam should leave a trail of thread."),
   TEXT("Bring me one length of cord. Braid it from a hide if you've any to spare.")},
  TEXT("Pull that cord snug. I want to see what stitch they used under the patch."),
  TEXT("Here's the sack. It was full at Frosthaven. Look for the split down at the wharf before you blame me.")},
 // 28  The Mule's Share
 {{TEXT("At Caravan Stop, follow the deep prints. A loaded mule walks on the backs of its feet."),
   TEXT("Kesh is out there drinking from our barrels. End it before the next crossing."),
   TEXT("Light a flare over the driver's grave at the lair. We'll raise the cairn where we see it.")},
  TEXT("The other drivers saw your light. They've brought a stone apiece.")},
 // 29  Black Noon
 {{TEXT("Stand at Sky Ladder and keep your eye on the sun. It comes across too quickly to chase."),
   TEXT("Read the long cracks at the Throne of Glass. Look for five lines that start together."),
   TEXT("That shadow belongs to the Scourge of Salt. Bring it down while there's light to fight by.")},
  TEXT("Look at the ground. One shadow per man again. What did you see on the glass?")},
 // 30  The Empty Sledge
 {{TEXT("Olvi tallies the loads at Frosthaven. Ask if my brother took the shore road."),
   TEXT("He sharpened one runner thin. Look for a pair of uneven marks in the snow at Frostfall."),
   TEXT("Search White Pass for the other glove. I tied the fingers shut with blue thread.")},
  TEXT("Hold it by the cuff. Is there a little loop in the wool?"),
  TEXT("Out of Frosthaven just before dawn. Turned inland by Frostfall. His left runner always cuts deeper.")},
 // 31  A Fourth Note
 {{TEXT("Wait at the Bells of Winter. Let the dogs go quiet, then count the whistles."),
   TEXT("Bryn at the inn can pick a song out of any racket. Hum her the extra note.")},
  TEXT("Bryn knew it straight away, didn't she? Who taught her?"),
  TEXT("I know that call. Gran used to go white when we whistled it. Tell Hal it means muster.")},
 // 32  The Ice Below
 {{TEXT("Clear three beasts off the ridge. I can't hear a man's voice with the pack at my back."),
   TEXT("Find the lid at the Blue Cut. Brush the snow off it. The shaft's right below."),
   TEXT("Stand still by the shaft. Let the echoes die down before you start counting.")},
  TEXT("Show me how he knocked. Here, use the heel of your hand.")},
 // 33  Twelve Coats Down
 {{TEXT("The Jarl took the whole drum up to Avalanche Keep. Cut him down. I'll bring the winch back."),
   TEXT("Break Hailbringer's hold on the Crown of Ice. I can't turn a wheel while that line's frozen."),
   TEXT("Send a light up from the Blue Cut. We'll set the winch where you stand.")},
  TEXT("I've got him by the belt now. Give the rope one last pull.")},
 // 34  Below the Black Stripe
 {{TEXT("Measure how far the ice rose at Frosthaven. The harbour chains keep a good mark."),
   TEXT("Find me a bit of painted planking along the wharf. Keep the ice on it.")},
  TEXT("Easy. Turn the painted side down and give me a look at the back.")},
 // 35  Four Warm Feet
 {{TEXT("Edla wraps her tongs in winter. Ask her for the pattern she uses for the grip."),
   TEXT("Four hides should cover the lot. You can get them from the beasts out on the road.")},
  TEXT("Good thick hides. Cut them in strips for me. The small one's got his paw out already."),
  TEXT("Fold the leather in two and turn the seam out. Four hides for that team. Eira knows the stitch.")},
 // 36  The Coin Under the Ice
 {{TEXT("Come into Cairnsend quietly. He looks away when he sees people running."),
   TEXT("Clear a patch of ice by the shop. You should see him looking up at you."),
   TEXT("Take the coin or give it to him. Either way I want him to stop reaching for it.")},
  TEXT("Did his hand close? I haven't had the nerve to look down there.")},
 // 37  Wake the Wharf
 {{TEXT("Follow the howling to Rimehowl's den. We can light the stoves once he's dead."),
   TEXT("One bright flare at Frosthaven will tell the night watch it's safe to get the pots out.")},
  TEXT("The watch sent a boy for soap. Had to ask around for the word.")},
 // 38  For a Missing Sleeve
 {{TEXT("Pick up windfalls in Autumnrest. Bruised ones will do if you pack them at the bottom."),
   TEXT("Find Rusk at his forge in Autumnrest. Hand him the apples before he starts on the buttons.")},
  TEXT("How much did he take for that sleeve? The dog only ate up to the elbow."),
  TEXT("Right, the whole barrel then. Tell Bryn we can call it even if she keeps that dog away from my other arm.")},
 // 39  When the Snow Stands Up
 {{TEXT("Look in the drifts at Long Winter. Even a man on snowshoes leaves a mark."),
   TEXT("Drive three raiders out of the snow line. I want my sentries to get a closer look."),
   TEXT("Hailbringer's raising an army out there. Break it at the Crown of Ice.")},
  TEXT("They brought a coat in from the pass. Did anybody find the man who wore it?")},
 // 40  The Road That Grew Back
 {{TEXT("Count the cut stumps at Pollen Grove. If a stump's got a fresh ring, it's grown back overnight."),
   TEXT("Take a sliver off the roots at Rootwell. Wrap it in cloth. I don't like the way they curl."),
   TEXT("Oli's the apothecary in Fernlight. Have him strip the bark before the sap runs out.")},
  TEXT("Did Oli find anything he could put a name to? I've still got the burial book."),
  TEXT("That's bone. Here, feel under the bark. Take this ring back to Elspeth. She knew the woman who wore it.")},
 // 41  Carved in Green
 {{TEXT("Wait by the Lantern Caps. They lean toward anything moving under the ground."),
   TEXT("Follow them to the Grove of Stone. Read the names before the lichen takes them."),
   TEXT("There's a Rootbinder among those stones. Kill it before the last name disappears.")},
  TEXT("I wrote them down before the stones moved. Read yours out, slowly.")},
 // 42  A Place to Lie
 {{TEXT("Break the Walking Grove at the Green Cathedral. I can hear my lad knocking under the road."),
   TEXT("Cut the rings out or carve their names where they lie. Leave the families something to visit."),
   TEXT("Give us a light over the Green Cathedral. I've got three carts full of headstones waiting.")},
  TEXT("It's very quiet underfoot. Shall we try putting the stones back?")},
 // 43  Unmoored
 {{TEXT("Check the mooring at Lilyport. If the line's cut clean, I'll have words with the cook."),
   TEXT("Reach off the jetty for the trailing end. I need to see what parted that rope."),
   TEXT("Braid a hide into cord and bring me two lengths. I'll tie her up on both sides this time.")},
  TEXT("Tie that end off to the post. What's made those little holes in the old line?")},
 // 44  The Lodger
 {{TEXT("It's the big boot at the hearth in Fernlight. Tip it slowly. The frog sleeps lightly."),
   TEXT("Marta runs an inn over at Starwell in Nightglass. Ask her if she's missing a key.")},
  TEXT("Did Marta know the number? I could swear we had a wall where that room should be."),
  TEXT("Room eight. Give that back here. Tell Ansel his lodger owes me six nights and a pair of socks.")},
 // 45  A Bell for the Deer
 {{TEXT("Ease into Fernlight with nothing on your heels. The herd scatters at the first sign of trouble."),
   TEXT("You'll find the snares at Orchid Den. Cut one loose and mind it doesn't grow round your wrist."),
   TEXT("The Thornback King's dragging the other ends behind him. Take him down.")},
  TEXT("Let me look at that twine. Careful, it's getting longer.")},
 // 46  Blue on the Crust
 {{TEXT("Find Ansel at the inn in Fernlight. He'll remember if you tell him there's flour at stake."),
   TEXT("Trap a bloom in a jar at Sporefen. Don't pull it up. It'll go to seed in your hand."),
   TEXT("Stand by the warmth in Fernlight and wait for the petals to open. Keep the lid on.")},
  TEXT("Bring the jar up to the window. Is that a leg?"),
  TEXT("Sporefen. The blue ones grew right out of the mud. Bring one back in a jar for Oli, will you?")},
 // 47  Gum and Gunwales
 {{TEXT("Ask Moss at the forge for a little iron pestle. He'll want to know if I've still got my teeth."),
   TEXT("One ingot pays the smith. Take two lumps of ore to the forge and bring the bar back here.")},
  TEXT("Set the iron on the bench. I haven't seen what he put on the handle yet."),
  TEXT("I know just what Udo needs. Send an ingot down to the boatyard and I'll collect it when I fit the handle.")},
 // 48  One Last Clutch
 {{TEXT("Get four of those raiders out of the trees. Their bowstrings go off like thunder up there."),
   TEXT("Keep still by the nest in Fernlight. They'll try their wings if there's a safe place to land.")},
  TEXT("Keep your voice down. Here, look in the basket. How many did you see take off?")},
 // 49  Salt for the Wound
 {{TEXT("Find Kavi, the apothecary in Ochre Steps on Sunscar Mesa. Ask how she salts a cut."),
   TEXT("Chip a red crystal loose in the Salt Gardens. Wrap it well away from your food."),
   TEXT("Bring me two stems from the herb beds. We need a dressing ready when the vine comes out.")},
  TEXT("Good. Bruise the leaves for me. I'll pull when you say."),
  TEXT("Cut a crystal from the red beds in the Salt Gardens. Only a grain in the wound. More will take the thumb.")},
 // 50  Twice the Change
 {{TEXT("Try the well at Starwell. Pay chits float for a while before the ink washes off."),
   TEXT("Take it to Prism Ford. The toll mark's struck into the stone there. Hold the seals together.")},
  TEXT("Hold the chit up against my lamp. Turn it till the wax goes clear.")},
 // 51  A Blind Man's Mark
 {{TEXT("Marta at the inn keeps her seal in her fist. Ask her to spread her fingers."),
   TEXT("Lose anyone who's following you on the way to the Orbits. The light can carry a long way."),
   TEXT("Wait at the Orbits till the mark throws a shadow. That's when you'll see how it's cut.")},
  TEXT("Show me the shape it made. Trace it here, in the soot."),
  TEXT("See the extra nick? It opens up in the light at the Orbits. Get there alone and wait for the shadow.")},
 // 52  A Berth for No One
 {{TEXT("There's a dry lamp in Violet Vale. Pick it up by the foot. A warm hand on the glass sets it off."),
   TEXT("Give one flash from Night Wharf. Wait till you see it come back on the water."),
   TEXT("Another flash from the same place. They need two before they'll bring the boats in.")},
  TEXT("How many lights answered? I had to put a hand over my own to read them.")},
 // 53  The Room Behind the Wall
 {{TEXT("The Mirror Castellan holds the key. Take him down and I'll keep Marta clear of the wall."),
   TEXT("Shatter the Hollow Crown at the Ninth Moon. We can't get through while it's watching."),
   TEXT("Take the key to Starwell. Open the room for the drowned or break the key off in the lock.")},
  TEXT("Marta says the wall's gone quiet. Come stand by the window with me.")},
 // 54  Looking for a Shadow
 {{TEXT("Ask Aven for a bottle of light at the apothecary. She'll want the bottle back."),
   TEXT("Look under the trees in Witchwood. His shadow's the one with a crooked heel."),
   TEXT("Set off the flare in Witchwood. Stand where the light will throw a shadow across your toes.")},
  TEXT("Move a step to the side. There's something standing behind you."),
  TEXT("Take this. Look by the trees in Witchwood before you strike a spark. There's only enough for one flash.")},
 // 55  The Wrong Way Up
 {{TEXT("Wait by the Orbits. Follow one falling star from the moment it starts to move."),
   TEXT("Vesper of Nine Moons is taking the stars. Bring the beast down before we lose the last of them.")},
  TEXT("Did they go out all at once? Listen, even the bottles have stopped rattling.")},
 // 56  Warm Wood
 {{TEXT("Pick through the driftwood on Night Wharf. A stripe as wide as a thumb, just above the waterline."),
   TEXT("Cut the maker's mark clear of the keel while there's still heat in the timber."),
   TEXT("Skeld builds ships in Frosthaven in Rimewatch. Ask him when he laid that keel.")},
  TEXT("Did Skeld know her? I've been warming my hands over this wood all night."),
  TEXT("Aye, my mark. That's my first boat. Tell Besso I cut that piece out before she ever touched the water.")},
 // 57  Supper for Two
 {{TEXT("Bring me two meals. If you take a fish to the inn, Marta will cook it. Bring both back to the forge."),
   TEXT("Go back for Marta. Ask her if she'll sit with me while we wait for our guest."),
   TEXT("Stay here in Starwell through supper. You can tell me if that spoon moves again.")},
  TEXT("The hearth's gone cold. How long did the three of us sit here?"),
  TEXT("I can shut the inn for one meal. Stay in Starwell a little longer. I want a good look at whoever's eating.")},
 // 58  A Crown of Borrowed Faces
 {{TEXT("Look for the family stone at Hushed Keep. Read the brothers' names out loud."),
   TEXT("Drive five raiders off the road. If one turns round with your face, keep going."),
   TEXT("The Hollow Crown's at the Ninth Moon. Shatter it before the men forget which face is theirs.")},
  TEXT("Tell me straight. Would you know me if you'd passed me on the road?")},
 // 59  Lantern Tax
 {{TEXT("Come quietly to Night Wharf. If anyone tails you, they'll hear the jars answer them."),
   TEXT("Ask Aven at the apothecary in Starwell what she can do with a voice in a jar.")},
  TEXT("I can see the flame through the clay. What did Aven put in there?"),
  TEXT("Here, I'll thread a wick through the cork. Hold it up to the wind for Mira. She'll know the tune.")},
 // 60  One Mast Too Many
 {{TEXT("Stand down at Black Anchorage and count every mast that swings with the tide."),
   TEXT("Look under the tar box at Black Anchorage. They'll have hidden the harbour book there."),
   TEXT("Ask Cora at the exchange in Coalheart who drew the last wages. Show her the page.")},
  TEXT("I know that flourish on the last line. Let me see the name above it."),
  TEXT("I paid it myself. Shoved the purse through a hole in the quay. Tell Maud to look up the Widow Bell.")},
 // 61  The Widow's Cargo
 {{TEXT("Check the ruts on Soot Road. There'll be grooves where the chain dragged behind the cart."),
   TEXT("Clear four raiders off the route. They've started charging us by the link."),
   TEXT("Work one link out at the Quiet Forge. Find one with seven little file marks on the edge.")},
  TEXT("Scrape the black off the flat side. I thought I knew every name on that ship.")},
 // 62  A Name in Hot Iron
 {{TEXT("Enna keeps the shipyard at Black Anchorage. Ask her to read the names cut into that keel."),
   TEXT("Take the iron to the Ribs of the Titan. Hold it in a flare until the names go red."),
   TEXT("Stay at the Ribs while the iron cools. Listen for a man knocking on wood.")},
  TEXT("Do it again. Knock the way you heard it. Please."),
  TEXT("Your iron's got the same names in the same order. Heat it at the Ribs of the Titan and listen to the wood.")},
 // 63  A Ship of Charcoal
 {{TEXT("The Oathbreaker took our adze as payment. He'll part with it when he's dead."),
   TEXT("Retrieve the royal adze at Ember Crown. Mind the edge. It cuts through old nails like butter."),
   TEXT("Bring me three logs for Enna. She'll lay them end to end and set the keel between.")},
  TEXT("Three sound logs and a blade I could shave with. Hold the bow line while we push.")},
 // 64  The Unpaid Crew
 {{TEXT("Kill the Ashen Sovereign. He still signs the levy every morning with his own hand."),
   TEXT("Put the war writ in the Furnace of Kings. Stay till the seal goes up with it."),
   TEXT("At Black Anchorage, tell the crew to turn for home or let them sail beyond the king's charts.")},
  TEXT("No more orders from the furnace. Here's the last page. Will you watch me close it?")},
 // 65  Under the Hearth
 {{TEXT("Reach under the hearth here at Coalheart. If it's smooth as an egg, that's the one."),
   TEXT("Orrin strikes his mark on half the iron in Coalheart. Ask him if he's ever seen it on stone.")},
  TEXT("What does Orrin reckon it's worth? A loaf or a week's baking?"),
  TEXT("Miners' pay. Rub it on your sleeve and you'll see the pick. Ysol can trade a stone like that for bread.")},
 // 66  Wind Written in Ash
 {{TEXT("Set the wet sheet out at Ashfang. Tie the corners down or you'll lose it to the wind."),
   TEXT("Stand at Coalheart long enough to tell which way the ash is blowing."),
   TEXT("Back to Ashfang. Fold the sheet face to face. If the dust comes off, leave it shut.")},
  TEXT("Open one corner toward the light. What colour did it come back?")},
 // 67  The Coldest Lunch
 {{TEXT("Ask Orla at the inn on Mill Road in Copperhill. She used to pack food for the watch."),
   TEXT("Bring two trail meals back here. A fish cooked at the inn will do the pair.")},
  TEXT("Set them down just as Orla showed you. I've borrowed a pair of smith's gloves."),
  TEXT("Fold one corner over and bake it hard. There's your handle. Take a fish to the kitchen for two trail meals.")},
 // 68  What the Beast Drank
 {{TEXT("Examine the trough at Crucible. Look underneath for a patch where the glass ran over."),
   TEXT("Cull three beasts from the herd here. I want to see which ones are shedding sparks."),
   TEXT("It's Cindermaw. Put him down before he drinks the river dry.")},
  TEXT("Give the water a stir with that stick. Is the bottom still glowing?")},
 // 69  The Last Dry Match
 {{TEXT("Lose the wreckers before you reach Black Anchorage. They'll follow a light straight to the wreck."),
   TEXT("Strike the match at Black Anchorage. Hold the flare high so the boy can see it from the reef."),
   TEXT("Get Perrin at the wharf to send a boat while the light holds.")},
  TEXT("There's a little pair of wet boots on my bench. Did Perrin find him in time?"),
  TEXT("Aye, I see him. Get a blanket to Enna. I'll have him ashore before that light goes out.")},
};
static_assert(UE_ARRAY_COUNT(QuestVoices)==UE_ARRAY_COUNT(Story::Jobs));
