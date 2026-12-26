[EntityEditorProps(category: "GameScripted/Character")]
class BFA_StandardBearerComponentClass : ScriptComponentClass {}
class BFA_StandardBearerComponent : ScriptComponent
{
 // Stable network indices. Append future standards to both lists in the same order.
 protected static ref array<ResourceName> s_Items = {
  "{63288062F83CE749}Prefabs/BFAStandard/Standard_Admec.et",
  "{31A3EFB7E1DA965D}Prefabs/BFAStandard/Standard_Arrow.et",
  "{B3EC8FEB5A910FAD}Prefabs/BFAStandard/Standard_Bastion.et",
  "{D553016FF5F80AF1}Prefabs/BFAStandard/Standard_Cinder.et",
  "{CC676181BAF794C4}Prefabs/BFAStandard/Standard_Dog.et",
  "{2BA82E72E6D60F8A}Prefabs/BFAStandard/Standard_Errant.et",
  "{6273C78363FDCA93}Prefabs/BFAStandard/Standard_Falcon.et",
  "{7F92A076A17F308D}Prefabs/BFAStandard/Standard_Green.et",
  "{00218FEC4D4C7702}Prefabs/BFAStandard/Standard_Hammer.et",
  "{D06A83AE77F1482F}Prefabs/BFAStandard/Standard_HQ.et",
  "{999EBB005113AD1E}Prefabs/BFAStandard/Standard_Red.et",
  "{A05FA441A591C8D3}Prefabs/BFAStandard/Standard_BFA.et"
 };
 protected static ref array<ResourceName> s_Visuals = {
  "{222D07A54802DD5F}Prefabs/BFAStandard/Visuals/Pole_Admec.et",
  "{2421FB5942E5C481}Prefabs/BFAStandard/Visuals/Pole_Arrow.et",
  "{CC51DE73FCC4552A}Prefabs/BFAStandard/Visuals/Pole_Bastion.et",
  "{681915844250BB8E}Prefabs/BFAStandard/Visuals/Pole_Cinder.et",
  "{DF0B1F766EF2716B}Prefabs/BFAStandard/Visuals/Pole_Dog.et",
  "{841E282C5111C373}Prefabs/BFAStandard/Visuals/Pole_Errant.et",
  "{694BA3D2D1274D73}Prefabs/BFAStandard/Visuals/Pole_Falcon.et",
  "{E8A7231A3A92E19B}Prefabs/BFAStandard/Visuals/Pole_Green.et",
  "{BC2606E290805F0D}Prefabs/BFAStandard/Visuals/Pole_Hammer.et",
  "{1782EC68D73B1B51}Prefabs/BFAStandard/Visuals/Pole_HQ.et",
  "{C0AA230384FB36D4}Prefabs/BFAStandard/Visuals/Pole_Red.et",
  "{E96BE7190D21C712}Prefabs/BFAStandard/Visuals/Pole_BFA.et"
 };
 [Attribute("0 0 0", UIWidgets.Coords, "Local grip offset")]
 protected vector m_Grip;
 [Attribute("0 0 0", UIWidgets.Coords, "Grip angles")]
 protected vector m_Angles;
 [RplProp(onRplName: "OnStandardChanged")]
 protected int m_Selected = -1;
 protected int m_Shown = -1;
 protected int m_Owned = -1;
 protected bool m_Dirty = true;
 protected SCR_InventoryStorageManagerComponent m_Inv;
 protected IEntity m_Pole;
 protected float m_Next;
 protected RplComponent m_Rpl;
 override void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner);
  m_Rpl=RplComponent.Cast(owner.FindComponent(RplComponent));
  SetEventMask(owner,EntityEvent.INIT | EntityEvent.FRAME);
 }
 override void EOnInit(IEntity owner)
 {
  if (m_Rpl && m_Rpl.IsProxy()) { OnStandardChanged(); return; }
  m_Inv = SCR_InventoryStorageManagerComponent.Cast(owner.FindComponent(SCR_InventoryStorageManagerComponent));
  if (!m_Inv) return;
  m_Inv.m_OnItemAddedInvoker.Insert(OnInventoryChange);
  m_Inv.m_OnItemRemovedInvoker.Insert(OnInventoryChange);
 }
 protected void OnInventoryChange(IEntity item, BaseInventoryStorageComponent storage)
 {
  m_Dirty = true;
 }
 protected void RefreshInventory()
 {
  if (!m_Inv) return;
  m_Dirty = false;
  m_Owned = -1;
  array<IEntity> items = {};
  m_Inv.GetItems(items);
  foreach (IEntity item : items)
  {
   if (!item || !item.GetPrefabData()) continue;
   int index = s_Items.Find(item.GetPrefabData().GetPrefabName());
   if (index < 0) continue;
   m_Owned = index;
   return;
  }
 }
 protected TNodeId m_Shoulder,m_Arm,m_Twist,m_Fore,m_Wrist,m_Hand;
 protected bool m_Posed;
 protected float m_Aim,m_ChestYaw;
 protected TNodeId m_Spine;
 protected IEntity m_Flying;
 protected BaseMagazineComponent m_Last;
 protected BaseWeaponComponent m_Gun;
 protected VObject m_Model;
 protected vector m_From,m_Speed;
 protected float m_Age;
 protected bool m_Reload;
 protected bool ShouldCarry(IEntity owner)
 {
  CharacterControllerComponent cc=CharacterControllerComponent.Cast(owner.FindComponent(CharacterControllerComponent));
  return cc && cc.GetLifeState()!=ECharacterLifeState.DEAD;
 }
 protected void PoseJoint(IEntity owner,Animation anim,TNodeId bone,vector parent[4],vector angles,out vector goal[4])
 {
  vector local[4],basePose[4],delta[4];
  anim.GetBoneLocalMatrix(bone,local);
  Math3D.MatrixMultiply4(parent,local,basePose);
  // Left-arm bones extend along local Y. Aim that axis in the torso
  // frame and parallel-transport the other axes to preserve bone roll.
  vector aim;
  if(bone==m_Arm)aim=vector.Lerp("-0.59 -0.64 0.49","-0.62 -0.55 0.56",m_Aim);
  else if(bone==m_Fore)aim=vector.Lerp("-0.08 0.33 0.94","-0.15 0.26 0.95",m_Aim);
  else aim=vector.Lerp("-0.04 0.27 0.96","-0.11 0.20 0.974",m_Aim);
  aim.Normalize();
  // Keep the hand nearly in line with the forearm. A small amount of
  // flex lets the fingers wrap around the vertical pole at both aim levels.
  float yaw=m_ChestYaw+m_Turn;
  angles[0]=angles[0]+yaw;
  Math3D.AnglesToMatrix(angles,goal);
  vector basis[4];
  Math3D.AnglesToMatrix(Vector(yaw,0,0),basis);
  vector axis=basis[0]*aim[0]+basis[1]*aim[1]+basis[2]*aim[2];
  vector correction=(goal[1]+axis)*(1.0/(1.0+vector.Dot(goal[1],axis)));
  goal[0]=goal[0]-correction*vector.Dot(goal[0],axis);
  goal[2]=goal[2]-correction*vector.Dot(goal[2],axis);
  goal[1]=axis;
  goal[3]=basePose[3];
  Math3D.MatrixInvMultiply4(basePose,goal,delta);
  delta[3]=vector.Zero;
  anim.SetBoneMatrix(owner,bone,delta);
 }
 protected void Hold(IEntity owner,float dt)
 {
  Animation anim=owner.GetAnimation();
  if(!anim)return;
  CharacterControllerComponent cc=CharacterControllerComponent.Cast(owner.FindComponent(CharacterControllerComponent));
  if(!cc)return;
  TickMagazine(owner,cc,dt);
  if(!m_Posed)
  {
   m_Spine=anim.GetBoneIndex("Spine3");
   m_Shoulder=anim.GetBoneIndex("LeftShoulder");
   m_Arm=anim.GetBoneIndex("LeftArm");
   m_Twist=anim.GetBoneIndex("LeftArmTwist");
   m_Fore=anim.GetBoneIndex("LeftForeArm");
   m_Wrist=anim.GetBoneIndex("LeftForeArmTwist");
   m_Hand=anim.GetBoneIndex("LeftHand");
   if(m_Shoulder==-1 || m_Arm==-1 || m_Twist==-1 || m_Fore==-1 || m_Wrist==-1 || m_Hand==-1)return;
   m_Posed=true;
  }
  // Let the shoulder and forearm trail a quick change of heading together.
  float lag=ShortTurn(m_PoleYaw-owner.GetYawPitchRoll()[0]);
  m_Turn+=(Math.Clamp(lag*0.35,-5,5)-m_Turn)*(1-Math.Pow(2.7182818,-20*dt));
  float target=0;
  if(cc.IsWeaponADS())target=1;
  m_Aim+=(target-m_Aim)*Math.Min(1,dt*10);
  vector parent[4],goal[4],twist[4];
  if(m_Spine!=-1)
  {
   anim.GetBoneMatrix(m_Spine,parent);
   m_ChestYaw=Math3D.MatrixToAngles(parent)[0];
  }
  anim.GetBoneMatrix(m_Shoulder,parent);
  PoseJoint(owner,anim,m_Arm,parent,vector.Lerp("-36.68 41.96 -132.5","-41.65 56.29 -139.21",m_Aim),goal);
  anim.GetBoneLocalMatrix(m_Twist,twist);
  Math3D.MatrixMultiply4(goal,twist,parent);
  PoseJoint(owner,anim,m_Fore,parent,vector.Lerp("84.5 43.87 -76","100.232 43.217 -71",m_Aim),goal);
  anim.GetBoneLocalMatrix(m_Wrist,twist);
  Math3D.MatrixMultiply4(goal,twist,parent);
  PoseJoint(owner,anim,m_Hand,parent,"-75.48 15.74 86.466",goal);
 }
 // Cosmetic only. Let the engine perform the inventory swap.
 protected void TickMagazine(IEntity owner,CharacterControllerComponent cc,float dt)
 {
  if(Replication.IsServer() && !GetGame().GetPlayerController())return;
  if(m_Flying)
  {
   m_Age+=dt;
   vector pos=m_From+m_Speed*m_Age;
   pos[1]=pos[1]-4.905*m_Age*m_Age;
   m_Flying.SetOrigin(pos);
   m_Flying.SetYawPitchRoll(Vector(owner.GetYawPitchRoll()[0],m_Age*350,m_Age*160));
   if(m_Age>1 || pos[1]<owner.GetWorld().GetSurfaceY(pos[0],pos[2])+0.04)delete m_Flying;
  }
  BaseWeaponManagerComponent wm=BaseWeaponManagerComponent.Cast(owner.FindComponent(BaseWeaponManagerComponent));
  if(!wm)return;
  BaseWeaponComponent gun=wm.GetCurrentWeapon();
  if(!gun || gun.GetWeaponType()!=EWeaponType.WT_HANDGUN || !gun.GetCurrentMuzzle())
  {
   m_Last=null;
   m_Gun=null;
   m_Reload=false;
   return;
  }
  BaseMagazineComponent mag=gun.GetCurrentMuzzle().GetMagazine();
  if(m_Gun==gun && m_Last && mag!=m_Last && m_Model && (cc.IsReloading() || m_Reload) && !m_Flying)
  {
   m_Flying=GetGame().SpawnEntity(GenericEntity,owner.GetWorld());
   if(m_Flying)
   {
    m_Flying.SetObject(m_Model,"");
    m_From=gun.GetOwner().GetOrigin();
    m_Flying.SetOrigin(m_From);
    m_Speed=owner.VectorToParent("1.35 -0.55 0.7");
    m_Age=0;
   }
  }
  if(mag && mag!=m_Last)m_Model=mag.GetOwner().GetVObject();
  m_Last=mag;
  m_Gun=gun;
  m_Reload=cc.IsReloading();
 }
 // Remote characters can have frame callbacks suspended. Only schedule
 // presentation for proxies that actually have a replicated standard.
 protected float m_LastProxyTime;
 protected void OnStandardChanged()
 {
  if(!GetGame())return;
  GetGame().GetCallqueue().Remove(UpdateProxy);
  m_Next=0;
  m_LastProxyTime=0;
  if(m_Selected<0 && !m_Pole && m_Shown<0)return;
  GetGame().GetCallqueue().CallLater(UpdateProxy,1,true);
 }
 protected void UpdateProxy()
 {
  IEntity unit=GetOwner();
  if(!unit || !m_Rpl || !m_Rpl.IsProxy())
  {
   GetGame().GetCallqueue().Remove(UpdateProxy);
   return;
  }
  float now=unit.GetWorld().GetWorldTime();
  float dt=Math.Clamp((now-m_LastProxyTime)*0.001,0.001,0.1);
  m_LastProxyTime=now;
  UpdateStandard(unit,dt);
  if(m_Pole)UpdateHeading(unit,dt);
  if(m_Selected<0)GetGame().GetCallqueue().Remove(UpdateProxy);
 }
 override void EOnFrame(IEntity owner,float timeSlice)
 {
  if(m_Rpl && m_Rpl.IsProxy())return;
  UpdateStandard(owner,timeSlice);
 }
 protected void UpdateStandard(IEntity owner,float timeSlice)
 {
  if (m_Pole)
  { Hold(owner,timeSlice); }
  m_Next-=timeSlice;
  if(m_Next>0)return;
  m_Next=0.15;
  if(!m_Rpl || !m_Rpl.IsProxy())
  {
   if (m_Dirty) RefreshInventory();
   int selected = -1;
   if (m_Owned >= 0 && ShouldCarry(owner)) selected = m_Owned;
   if (selected != m_Selected)
   {
    m_Selected = selected;
    if (m_Rpl) Replication.BumpMe();
   }
  }
  if (m_Shown != m_Selected)
  {
   ClearPole();
   m_Shown = m_Selected;
  }
  if (m_Selected < 0 || m_Selected >= s_Visuals.Count()) return;
  if(m_Pole || !owner.GetAnimation())return;
  TNodeId bone=owner.GetAnimation().GetBoneIndex("LeftHand");

  if(bone==-1)return;
  Resource r=Resource.Load(s_Visuals[m_Selected]);
  if(!r || !r.IsValid())return;
  m_Pole=GetGame().SpawnEntityPrefab(r,owner.GetWorld());
  if(!m_Pole)return;
  m_Hand=bone;
  owner.AddChild(m_Pole,bone);
  m_PoleYaw=owner.GetYawPitchRoll()[0];
  m_Turn=0;
  if(!m_Rpl || !m_Rpl.IsProxy())SetEventMask(owner,EntityEvent.POSTFRAME);
  AlignPole(owner);
 }
 // Sample after the character has finished turning. Rebuild the grip
 // from its bone-space offset so a stale world transform cannot accumulate.
 protected float m_PoleYaw;
 protected float m_Turn;
 protected static float ShortTurn(float a)
 {
  while(a>180)a-=360;
  while(a< -180)a+=360;
  return a;
 }
 override void EOnPostFrame(IEntity owner,float timeSlice)
 {
  if(!m_Rpl || !m_Rpl.IsProxy())UpdateHeading(owner,timeSlice);
 }
 protected void UpdateHeading(IEntity owner,float timeSlice)
 {
  if(!m_Pole)return;
  float heading=owner.GetYawPitchRoll()[0];
  float diff=ShortTurn(heading-m_PoleYaw);
  float remaining=diff*Math.Pow(2.7182818,-12*timeSlice);
  m_PoleYaw=ShortTurn(heading-remaining);
  AlignPole(owner);
 }
 protected void AlignPole(IEntity owner)
 {
  Animation anim=owner.GetAnimation();
  if(!anim || m_Hand==-1)return;
  vector hand[4],pose[4];
  anim.GetBoneMatrix(m_Hand,hand);
  vector offset=m_Grip+Vector(-0.06719,0.09649,-0.01631);
  vector angles=m_Angles;
  angles[0]=angles[0]+m_PoleYaw;
  Math3D.AnglesToMatrix(angles,pose);
  pose[3]=owner.CoordToParent(hand[3]+hand[0]*offset[0]+hand[1]*offset[1]+hand[2]*offset[2]);
  m_Pole.SetTransform(pose);
 }
 protected void ClearPole()
 {
  IEntity character=GetOwner(); if(character)ClearEventMask(character,EntityEvent.POSTFRAME);
  if(m_Posed && character && character.GetAnimation())
  {
   vector ident[4];
   Math3D.MatrixIdentity4(ident);
   character.GetAnimation().SetBoneMatrix(character,m_Arm,ident);
   character.GetAnimation().SetBoneMatrix(character,m_Fore,ident);
   character.GetAnimation().SetBoneMatrix(character,m_Hand,ident);
  }
  m_Posed=false;
  m_Last=null;
  m_Gun=null;
  m_Model=null;
  if(m_Flying)delete m_Flying;
  if(m_Pole)SCR_EntityHelper.DeleteEntityAndChildren(m_Pole);
  m_Pole=null;
 }
 override void OnDelete(IEntity owner)
 {
  if(GetGame())GetGame().GetCallqueue().Remove(UpdateProxy);
  if(m_Flying)delete m_Flying;
  if (m_Inv)
  {
   m_Inv.m_OnItemAddedInvoker.Remove(OnInventoryChange);
   m_Inv.m_OnItemRemovedInvoker.Remove(OnInventoryChange);
  }
  super.OnDelete(owner);
 }
}







