#include <gtest/gtest.h>

#include <sstream>

#include <Poco/AutoPtr.h>
#include <Poco/DOM/DOMParser.h>
#include <Poco/DOM/DOMWriter.h>
#include <Poco/DOM/Document.h>
#include <Poco/DOM/DocumentType.h>
#include <Poco/DOM/Entity.h>
#include <Poco/DOM/NamedNodeMap.h>
#include <Poco/DOM/Notation.h>
#include <Poco/XML/XMLException.h>
#include <Poco/XML/XMLWriter.h>

TEST(XMLWriter, RoundTripsDTDSystemIdentifiers)
{
    using namespace Poco::XML;
    DOMParser parser;
    for (const auto & external_id : {
             R"(SYSTEM 'file"name&suffix')",
             R"(PUBLIC "example" 'file"name&suffix')",
             R"(SYSTEM "file'name")",
             R"(SYSTEM "ordinary-file")"})
    {
        SCOPED_TRACE(external_id);
        const std::string xml = std::string("<!DOCTYPE root ") + external_id
            + " [<!NOTATION format " + external_id + "><!ENTITY file " + external_id + " NDATA format>]><root/>";
        Poco::AutoPtr<Document> original = parser.parseString(xml);
        std::ostringstream output;
        DOMWriter().writeNode(output, original);
        Poco::AutoPtr<Document> copy = parser.parseString(output.str());

        ASSERT_TRUE(copy->doctype());
        EXPECT_EQ(copy->doctype()->systemId(), original->doctype()->systemId());
        EXPECT_EQ(copy->doctype()->publicId(), original->doctype()->publicId());

        Poco::AutoPtr<NamedNodeMap> notations = copy->doctype()->notations();
        const auto * notation = dynamic_cast<const Notation *>(notations->getNamedItem("format"));
        ASSERT_TRUE(notation);
        EXPECT_EQ(notation->systemId(), original->doctype()->systemId());
        EXPECT_EQ(notation->publicId(), original->doctype()->publicId());

        Poco::AutoPtr<NamedNodeMap> entities = copy->doctype()->entities();
        const auto * entity = dynamic_cast<const Entity *>(entities->getNamedItem("file"));
        ASSERT_TRUE(entity);
        EXPECT_EQ(entity->systemId(), original->doctype()->systemId());
        EXPECT_EQ(entity->publicId(), original->doctype()->publicId());
        EXPECT_EQ(entity->notationName(), "format");
    }
}

TEST(XMLWriter, RejectsSystemIdentifiersWithBothDelimiters)
{
    using namespace Poco::XML;
    const XMLString system_id = "file'\"name";
    {
        std::ostringstream output;
        XMLWriter writer(output, 0);
        EXPECT_THROW(writer.startDTD("root", "", system_id), XMLException);
    }
    {
        std::ostringstream output;
        XMLWriter writer(output, 0);
        writer.startDTD("root", "", "");
        EXPECT_THROW(writer.notationDecl("format", nullptr, &system_id), XMLException);
    }
    {
        std::ostringstream output;
        XMLWriter writer(output, 0);
        writer.startDTD("root", "", "");
        EXPECT_THROW(writer.unparsedEntityDecl("file", nullptr, system_id, "format"), XMLException);
    }
}
