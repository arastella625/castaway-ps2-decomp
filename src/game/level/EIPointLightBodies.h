// EIPointLight's constructor and SetPosition: out of line in EIPointLight.cpp, and inside
// EIPortalPointLight's functions, whose file defines EIPOINTLIGHT_BODY as inline.

extern bool m_haveLightsChanged; // 0x4920C0  Wii: EILight::m_haveLightsChanged

EIPOINTLIGHT_BODY EIPointLight::EIPointLight()
{
    mPos = EVec3(0.0f);
    mTileX = mTileY = 0;
    mRoomId = -1;
    mFalloffStart = 10.0f;
    mFalloffEnd = 20.0f;
    mHasFalloff = true;
    EIPointLight::Setup();
}

EIPOINTLIGHT_BODY void EIPointLight::SetPosition(const EVec3 &pos)
{
    mPos = pos;
    s16 id, room;
    GetLocationId(id, room);
    int x = (int)pos.x;
    int y = (int)pos.y;
    if (x != mTileX || y != mTileY || mRoomId != room) {
        mTileX = x;
        mTileY = y;
        mRoomId = room;
        m_haveLightsChanged = true;
    }
}
