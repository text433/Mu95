from mathutils import Vector
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
# (width, depth, length) axes of our space in the space of the original model
WEAPON = (-Z, X, -Y)
ITEMS = {'Sword15': ('00-swords/014', WEAPON), 'Axe08': ('01-axes/007', WEAPON), 'Staff05': ('05-staffs/004', (X, Z, -Y)),
         'Shield06': ('06-shields/005', (-Y, X, Z)), 'Potion04': ('14-potions/003', (X, Y, Z)), 'Jewel01': ('14-potions/013', (X, Y, Z))}
