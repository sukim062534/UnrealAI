#include "Misc/AutomationTest.h"
#include "../LlamaChatClient.h"

BEGIN_DEFINE_SPEC(FLlamaChatClientSpec, "UnrealAI.LlamaChatClient",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	ULlamaChatClient* Client;
END_DEFINE_SPEC(FLlamaChatClientSpec)

void FLlamaChatClientSpec::Define()
{
	BeforeEach([this]()
	{
		Client = NewObject<ULlamaChatClient>();
		Client->ModelName = TEXT("gemma");
		Client->Temperature = 0.7f;
		Client->MaxTokens = 512;
	});

	Describe("BuildRequestJson", [this]()
	{
		It("serializes role and content for each message", [this]()
		{
			TArray<FChatMessage> Msgs;
			Msgs.Add(FChatMessage(ELlamaRole::User, TEXT("hello")));
			const FString Json = Client->BuildRequestJson(Msgs);

			TestTrue("contains model", Json.Contains(TEXT("\"model\":\"gemma\"")));
			TestTrue("contains user role", Json.Contains(TEXT("\"role\":\"user\"")));
			TestTrue("contains content", Json.Contains(TEXT("\"content\":\"hello\"")));
			TestTrue("stream false", Json.Contains(TEXT("\"stream\":false")));
		});
	});

	Describe("ParseResponseJson", [this]()
	{
		It("extracts assistant content", [this]()
		{
			const FString Body = TEXT("{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"hi there\"}}]}");
			FString Content, Error;
			const bool bOk = Client->ParseResponseJson(Body, Content, Error);
			TestTrue("parse ok", bOk);
			TestEqual("content", Content, FString(TEXT("hi there")));
		});

		It("fails on missing choices", [this]()
		{
			const FString Body = TEXT("{\"foo\":true}");
			FString Content, Error;
			const bool bOk = Client->ParseResponseJson(Body, Content, Error);
			TestFalse("parse fails", bOk);
			TestFalse("error set", Error.IsEmpty());
		});
	});
}
