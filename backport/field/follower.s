CommonScript_CfruFollowerGreeting:
    LockAll
    FacePlayer
    .short SCRCMD_CFRUFOLLOWERGREETING, VAR_0x8000, VAR_0x8001
    GoToIfEq VAR_0x8000, SPECIES_NONE, FollowerGreetingEnd
    PlayCry VAR_0x8000
    AddVar VAR_0x8001, CommonStrings_Text_CfruFollowerUnwell
    MessageVar VAR_0x8001
    WaitButton
    CloseMessage
FollowerGreetingEnd:
    ReleaseAll
    End
