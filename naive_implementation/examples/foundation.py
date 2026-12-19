from tl_experimental import Mission, Problem, Master, Disciple, TLSystem, Capacity

master = Master("M0")
disciple = Disciple("D0")
system = TLSystem(Mission("Discover a relation in observations"),
                  Problem("Unknown relation"), master=master, disciples=[disciple])
system.add_resource("observations", [(1, 2), (2, 4)])
capacity = Capacity("Explore candidate relations")
system.add_object(capacity)
system.associate_capacity(disciple.id, capacity.id)
system.relate(master.id, disciple.id)
print(system.inspect_structure())
