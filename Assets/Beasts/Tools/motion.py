"""Bake in-place quadruped actions. Joint coordinates use cm, +X forward, +Y left.

Each step is solved from the planted paw up. A linearly advancing actor at
clip_info(..., 'Walk')['speed_cm_s'] cancels the paw velocity during stance.
No drivers, constraints or control bones need to travel with the FBX.

Movement studies
    https://www.youtube.com/watch?v=5LabWRzjlf4  SloMo Ref, grizzly pace
    https://www.youtube.com/watch?v=l_Mrsuwa7OY  My view of nature, male lion
    https://www.youtube.com/watch?v=fzaSRNTbJX8  Kuzillon, four-beat walk
    https://www.youtube.com/watch?v=OJm6AecVwZM  Animation Mentor, quadruped walk
"""
import bpy
from mathutils import Matrix, Vector as V
from math import sin, cos, tau, pi, sqrt, atan2, radians, acos

MAP = Matrix(((0.,1.,0.),(-1.,0.,0.),(0.,0.,1.)))
AX, AY, AZ = V((1,0,0)), V((0,1,0)), V((0,0,1))
ZERO = V((0,0,0))
EYE = Matrix.Identity(3)


def clip_info(data, name):
    bear = data["species"].lower().startswith(("bear", "grizz"))
    frames = dict(Idle=120, Walk=40 if bear else 36, Attack=48 if bear else 39)[name]
    length = float(data.get("stride_cm", 145 if bear else 155)) if name == "Walk" else 0.
    info = dict(fps=30, frames=frames, seconds=frames/30., stride_cm=length,
                speed_cm_s=length*30/frames)
    if name=="Attack":
        info.update(impact_frame=1+round(.5*frames), hit_bone="frontpaw_"+("L" if bear else "R"))
    return info


def _joints(data):
    return {n:(p, V(tuple(a)), V(tuple(b))) for n,(p,a,b) in data["bones"].items()}


def _order(specs):
    ordered = []
    for name in specs:
        line, n = [], name
        while n and n not in ordered:
            if n in line:
                raise ValueError("Circular bone hierarchy at "+n)
            line.append(n)
            n = specs[n][0]
        ordered.extend(reversed(line))
    return ordered


def create_rig(data):
    if bpy.context.object and bpy.context.object.mode != 'OBJECT':
        bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.select_all(action='DESELECT')
    label = data['species']
    skeleton = bpy.data.armatures.new(label+'_Skeleton')
    rig = bpy.data.objects.new(label+'_Rig', skeleton)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    rig.show_in_front = True
    skeleton.display_type = 'STICK'
    specs = _joints(data)
    bpy.ops.object.mode_set(mode='EDIT')
    for name in _order(specs):
        parent, a, b = specs[name]
        if (b-a).length < .01:
            raise ValueError('Degenerate bone '+name)
        bone = skeleton.edit_bones.new(name)
        bone.head, bone.tail = MAP@a, MAP@b
        bone.use_deform = True
        if parent:
            bone.parent = skeleton.edit_bones[parent]
        # Only the scapula and hip need a small sliding freedom under the skin.
        bone.use_connect = False
        ref = MAP@AY if abs((b-a).normalized().dot(AY)) < .96 else AZ
        bone.align_roll(ref)
    bpy.ops.object.mode_set(mode='OBJECT')
    for bone in rig.pose.bones:
        bone.rotation_mode = 'QUATERNION'
    bpy.context.view_layer.update()
    return rig


def rest(rig):
    if rig.animation_data:
        rig.animation_data.action = None
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()


def _turn(up=0., yaw=0., bank=0.):
    """Degrees. Positive up lifts the muzzle, positive yaw turns to the left."""
    return (Matrix.Rotation(radians(yaw),3,'Z') @ Matrix.Rotation(-radians(up),3,'Y')
            @ Matrix.Rotation(radians(bank),3,'X'))


def _sat(t):
    return min(1.,max(0.,t))


def _smooth(t):
    t = _sat(t)
    return t*t*t*(t*(6*t-15)+10)


def _beat(t, keys):
    """Cubic Hermite with flat extrema and limited tangents."""
    if t<=keys[0][0]:
        return keys[0][1]
    def slope(i):
        if not (0<i<len(keys)-1):
            return 0.
        ta,a=keys[i-1]
        tb,b=keys[i]
        tc,c=keys[i+1]
        left=(b-a)/(tb-ta)
        right=(c-b)/(tc-tb)
        return 2.*left*right/(left+right) if left*right>0. else 0.
    for i in range(1,len(keys)):
        t1,k1=keys[i]
        if t<=t1:
            t0,k0=keys[i-1]
            dt=t1-t0
            u=(t-t0)/dt
            return k0+(k1-k0)*u*u*(3.-2.*u) + dt*u*(1.-u)*((1.-u)*slope(i-1)-u*slope(i))
    return keys[-1][1]


def _pulse(t, a, peak, b):
    return _smooth((t-a)/(peak-a))*_smooth((b-t)/(b-peak))


def _two_link(a, c, upper, lower, pole):
    delta = c-a
    d = max(delta.length, 1.e-5)
    u = delta/d
    fwd = (pole-u*pole.dot(u)).normalized()
    along = (d*d+upper*upper-lower*lower)/(2.*d)
    return a + u*along + fwd*sqrt(max(0.,upper*upper-along*along))


def _limb(a, d, lengths, distal, sign, side):
    """Analytic three-link solve. Preserve fetlock orientation where possible.

    As the stride extends, allow the wrist or hock to unfold before sliding
    the scapular/trunk attachment, keeping the paw exactly on its path.
    """
    l1,l2,l3 = lengths
    v = d-a
    radius = max(.01,v.length)
    cap = (l1+l2)*.991
    maximum = cap+l3*.983
    excess = radius-maximum
    # A rounded reach limit spreads deceleration across stance transitions.
    take = .5*(excess+sqrt(excess*excess+6.))
    if take>.001:
        a += v*(take/radius)
        v = d-a
        radius = v.length
    u = v.normalized()
    q = distal.normalized()
    # The lower leg points into a cone about the line to the planted paw.
    cosine = (radius**2+l3**2-cap**2)/(2.*radius*l3)
    if cosine>-.98:
        limit = acos(min(1.,cosine))
        actual = acos(min(1.,max(-1.,q.dot(u))))
        if actual>.001:
            r = actual/limit
            ang = actual/(1.+r**5.)**.2
            pole = (q-u*q.dot(u)).normalized()
            q = u*cos(ang) + pole*sin(ang)
    c = d-q*l3
    # Keep elbows behind the ribcage and knees in front of the hocks.
    # Carry the elbow pole with the arm when it reaches out to strike.
    reach = (c-a).normalized()
    bend = V((-reach.z*sign,.052*side,reach.x*sign))
    b = _two_link(a,c,l1,l2,bend)
    return a,b,c,d


class _Pose:
    def __init__(self,data,clip,t):
        self.spec = _joints(data)
        self.labels = _order(self.spec)
        self.bear = data['species'].lower().startswith(('bear','grizz'))
        self.info = clip_info(data, clip)
        self.clip = clip
        self.t = t
        self.side = 1. if self.bear else -1.
        self.duty = .66 if self.bear else .615
        # The grizzly travels closer to a pace. The lion uses four even beats.
        self.offset = .17 if self.bear else .225
        self.strike = clip == 'Attack'
        self.gait = clip == 'Walk'
        self.heads = {}
        self.delta = {}
        self._body()
        for side in (1,-1):
            self._leg(side,True)
            self._leg(side,False)
        for n in self.labels:
            if n not in self.heads:
                self._inherit(n)

    def _point(self,n,v):
        return self.heads[n]+self.delta[n]@(v-self.spec[n][1])

    def _parent_point(self,n):
        p,a,_ = self.spec[n]
        return self._point(p,a) if p else a.copy()

    def _inherit(self,n):
        p = self.spec[n][0]
        self._put(n,self.delta[p] if p else EYE)

    def _put(self,n,rot,pos=None):
        self.heads[n] = self._parent_point(n) if pos is None else pos
        self.delta[n] = rot

    def _link(self,n,a,b):
        old = self.spec[n][2]-self.spec[n][1]
        rot = old.rotation_difference(b-a).to_matrix()
        self._put(n,rot,a)

    def _phase(self,side,front):
        return (self.t-(self.offset if front else 0.)-(.5 if side<0. else 0.))%1.

    def _body(self):
        t,bear = self.t,self.bear
        s = self.side
        theta=t*tau
        sn = sin(theta)


        if self.gait:
            hind = theta-tau*.29
            fore = hind-tau*self.offset
            side = (3.9 if bear else 2.1)*cos(hind)
            # The hip follows the supporting hind leg. The thorax follows the
            # later front contact, setting up the counterbend through the back.
            lift = (2.0 if bear else 1.75)*cos(2*hind-.22)-1.35
            fore_lift = (1.95 if bear else 2.0)*cos(2*fore-.42)-1.25
            bridge= (fore_lift-lift)*.51
            shift = V((-.72*sin(2*hind),side,lift))
            pel = (bridge, (5.1 if bear else 6.4)*sin(hind), (3.8 if bear else 3.2)*cos(hind+.32))
            mid = (bridge+.38*cos(2*hind+.35), (-1.3 if bear else -2.8)*sin(hind)*.95, 1.3*cos(hind))
            chest=(bridge-.9*sin(2*fore), 1.6*sin(fore), (3.7 if bear else 4.1)*cos(fore))
            neck = (1.0*sin(2*fore-.7),-1.75*cos(fore),-.72*cos(fore))
            skull = ((1.65 if bear else 1.08)*sin(2*fore-.95),-1.6*cos(fore-.1),-.7*cos(fore))
            gape = (2.6 if bear else 1.5)+1.25*sin(2*fore)
            flick = [_pulse(t,.22,.28,.41),0.]
        elif self.strike:
            # Anticipation, transfer off the attacking foreleg, reach, deceleration.
            coil = _pulse(t,.0,.248,.465)
            reach = _pulse(t,.178,.384,.571)
            hit = _pulse(t,.354,.505,.727)
            push = _pulse(t,.43,.61,.84)
            strain = _pulse(t,.095,.407,.895)
            brace = _pulse(t,.087,.34,.735)
            shift = V((-7.5*coil+9.8*hit+3.8*push,-s*(6.1*brace+2.4*hit),
                       -9.4*coil+1.9*reach-6.3*hit-5.9*push))
            pel = (-3.7*coil+4.4*reach-2.5*push,s*(2.8*coil-4.4*hit),s*2.2*brace)
            mid = (-4.8*coil+6.0*reach-3.6*push,s*(-3.1*coil+1.2*hit),s*(3.1*brace-3.3*hit))
            chest = (-5.6*coil+8.2*reach-6.9*push,s*(7.1*reach-12.5*hit-3.1*push),
                      s*(8.8*reach-7.4*hit))
            # Shift the skull away to give the moving paw a clear travel lane.
            neck = (2.6*coil+4.7*reach-3.2*hit, s*(-7.4*reach-3.4*hit),-s*3.9*hit)
            skull = (3.5*coil+8.3*reach-6.1*hit-2.8*push, s*(-7.5*reach-5.4*hit),-s*4.3*hit)
            gape = (7.5 if bear else 8.8) * _pulse(t,.136,.451,.77)
            flick = [1.2*strain, 1.2*strain]
        else:
            breath = .77*sin(theta-.42)+.23*sin(2*theta-.68)
            scan = _beat(t,[(0,0),(.15,0),(.29,6.),(.43,6.4),(.62,-4.6),(.73,-4.),(1,0)])
            sniff = _pulse(t,.52,.59,.68)*1.3+_pulse(t,.66,.72,.8)*.86
            shift = V((.38*sn,.87*sin(theta+.17),.46*breath))
            pel = (.28*breath,.36*sn,.68*sn)
            mid = (.68*breath,-.23*sn,-.22*sn)
            chest = (.95*breath+.16*sn,.36*scan,-.39*sn)
            neck = (.85*breath-1.05*sniff,.69*scan,-.53*sn)
            skull = (1.22*breath-2.45*sniff,scan,-.28*scan)
            gape = 1.85+.97*sn+.8*sniff
            flick = [_pulse(t,.185,.213,.261)+.73*_pulse(t,.286,.319,.358),
                     _pulse(t,.56,.604,.693)]
        self._put('root', EYE)
        self._put('pelvis',_turn(*pel),self.spec['pelvis'][1]+shift)
        for n,v in (('spine',mid),('chest',chest),('neck',neck),('head',skull)):
            self._put(n,_turn(*v))
        if 'jaw' in self.spec:
            self._put('jaw',self.delta['head']@_turn(-gape))
        for i,ear in enumerate(('ear_L','ear_R')):
            if ear in self.spec:
                sign = (1 if i==0 else -1)
                self._put(ear,self.delta['head']@_turn(13.*flick[i],sign*12.*flick[i],-sign*9.*flick[i]))
        for i in range(1,15):
            label='tail_'+str(i)
            if label not in self.spec:
                break
            u = i/6.
            lag = theta-2.35*u
            if self.gait:
                yaw = (6.+9.8*u)*sin(lag+.7)
                up = 5.3*sin(2.*lag+.31)
                roll=(5.+10.*u)*sin(lag-.22)
            elif self.strike:
                phase = max(0.,min(1.,t-.12*u))
                yaw = s*(17.+7.*u)*(_pulse(phase,.10,.34,.51)-_pulse(phase,.39,.57,.82))
                up = -(14.+10.*u)*_pulse(phase,.068,.376,.78)
                roll= s*16.*(1.-.3*u)*_pulse(phase,.21,.54,.86)
            else:
                yaw = (3.+13.*u**2)*sin(lag+1.6) + 7.5*u*u*cos(2.0*lag)
                up = -1.9*sn+(3.+5.*u)*cos(lag)
                roll= (4.+11.*u)*cos(lag+.68)
            self._put(label,_turn(up,yaw,roll))

    def _leg(self,side,front):
        suffix = '_L' if side>0 else '_R'
        parts = ['arm','forearm','hand','frontpaw'] if front else ['thigh','shin','foot','backpaw']
        arm,forearm,hand,paw = [n+suffix for n in parts]
        scap = 'scapula'+suffix
        upper,lower,carpal,toes = [self.spec[n] for n in (arm,forearm,hand,paw)]
        a0,b0,c0,d0 = [part[1] for part in (upper,lower,carpal,toes)]
        lengths = [(p[2]-p[1]).length for p in (upper,lower,carpal)]
        d = d0.copy()
        t = self.t
        pitch = yaw = swing = roll = wrist = 0.
        strike = self.strike and front and side==self.side
        q = self._phase(side,front)
        travel = self.info['stride_cm']
        if self.gait:
            u = _sat((q-self.duty)/(1.-self.duty))
            # At both ends of the free swing the foot travels at -actor speed.
            d.x += travel*(self.duty*.5-q+u*u*(3.-2.*u))
            swing = sin(pi*u)**2
            d.y += side*(3.5 if self.bear else 2.2)*swing
            # Preserve the original asymmetric stance, but don't force one hind
            # leg to trail on every step of the lion's stride.
            if not front and not self.bear:
                d.x -= side*6.
            lift = (13. if self.bear else 12.5) if front else (10. if self.bear else 9.)
            d.z += lift*swing*(1.0+.17*sin(tau*u))
            pitch = (-24. if front else -17.)*_pulse(u,.01,.345,.74)+9.*_pulse(u,.64,.83,1.)
            yaw = side*(4. if self.bear else 2.)*swing
            wrist = (-17. if front else -3.)*_pulse(u,.0,.36,.86)+7.*_pulse(u,.57,.84,1.)
            # The toe cannot sweep under the floor as the heel peels away.
            pitch = max(pitch,-.80*max(d.z-d0.z,0.)/(toes[2]-d0).length*180./pi)
        if strike:
            # Hold the other three feet. Draw the paw out and up, strike across
            # the line of the muzzle, then settle the shoulder over the toes.
            reach = sum(lengths)
            def arc(*keys):
                return _beat(t,[(.115,0.)]+list(keys)+[(.82,0.)])
            d.x += reach*arc((.225,-.06),(.352,.25),(.438,.665),(.505,.98),(.64,.41),(.727,.13))
            d.y += side*reach*arc((.255,.15),(.38,.401),(.464,.25),(.564,-.13),(.694,.025))
            d.z += reach*arc((.224,.14),(.34,.556),(.416,.742),(.5,.60),(.61,.176),(.725,.089))
            yaw = side*arc((.343,16.),(.45,-5.),(.56,-19.),(.68,3.))
            pitch = arc((.236,-21.),(.374,15.),(.463,22.),(.563,-21.),(.69,-16.))
            roll = side*arc((.35,-14.),(.48,11.),(.60,7.))
            wrist = arc((.27,-23.),(.415,3.),(.51,2.),(.7,-15.))
        if front:
            scap_top = self._parent_point(scap)
            a = self._point('chest',a0)
            if self.gait:
                # Forward scapular slide is most evident at reach, while its
                # dorsal crest rises as the limb bears the animal's weight.
                a += V(((d.x-d0.x)*.285, -side*1.7*swing, -3.2*swing-.8))
            elif self.strike:
                if strike:
                    a += V((8.3*_pulse(t,.28,.494,.68),side*4.8*_pulse(t,.176,.385,.566),
                            3.*_pulse(t,.17,.37,.493)))
                else:
                    a.x -= 5.3*_pulse(t,.311,.50,.73)
        else:
            a = self._parent_point(arm)
            if self.gait:
                a.x += (d.x-d0.x)*.09
        # Tilt the metapod toward the swing path and fold on the passing pose.
        v0,v = d0-a0,d-a
        lean = (atan2(v.x,-v.z)-atan2(v0.x,-v0.z))*180./pi
        lean = min(108.,max(-64.,lean))
        distal = _turn(lean*(.93 if front else .83)+wrist, yaw*.4,-roll*.46)@(d0-c0)
        a,b,c,d = _limb(a,d,lengths,distal,-1 if front else 1,side)
        if front:
            self._link(scap,scap_top,a)
        for n,start,end in ((arm,a,b),(forearm,b,c),(hand,c,d)):
            self._link(n,start,end)
        self._put(paw,_turn(pitch,yaw,roll),d)


def make_action(rig,data,name):
    """Bake one clean cycle, set active take and Blender playback range."""
    rest(rig)
    info=clip_info(data,name)
    action = bpy.data.actions.new(data['species']+'_'+name)
    action.use_fake_user=True
    track = rig.animation_data_create()
    track.action=action
    scene = bpy.context.scene
    scene.render.fps=info['fps']
    scene.render.fps_base=1.
    scene.frame_start=1
    scene.frame_end=info['frames']+1
    spec = _joints(data)
    order = _order(spec)
    bind = {n:rig.data.bones[n].matrix_local.copy() for n in order}
    base = {n:(bind[n].inverted()@bind[spec[n][0]] if spec[n][0] else bind[n].inverted()) for n in order}
    prev = {}
    identity = Matrix.Identity(4)
    for frame in range(1,scene.frame_end+1):
        t=((frame-1)%info['frames'])/info['frames']
        pose = _Pose(data,name,t)
        inverse = {None:identity, '':identity}
        for n in order:
            pb = rig.pose.bones[n]
            # Convert global design-space rotations back to the Blender bind
            # frame, then to relative armature channels independent of the rig.
            world = ((MAP@pose.delta[n]@MAP.transposed())@bind[n].to_3x3()).to_4x4()
            world.translation = MAP@pose.heads[n]
            inverse[n] = world.inverted()
            basis = base[n]@inverse[spec[n][0]]@world
            q = basis.to_quaternion()
            if n in prev and q.dot(prev[n])<0.:
                q.negate()
            prev[n] = q
            pb.rotation_quaternion = q
            loc = basis.translation
            pb.location = ZERO if loc.length<.0001 else loc
            pb.keyframe_insert(data_path="rotation_quaternion", frame=frame, group=n)
            pb.keyframe_insert(data_path="location", frame=frame, group=n)
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for fc in bag.fcurves:
                    for key in fc.keyframe_points:
                        key.interpolation='LINEAR'
    scene.frame_set(1)
    bpy.context.view_layer.update()
    return action
