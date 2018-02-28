var Thread = Java.type("java.lang.Thread");

// normal string
var message_0 = {
  argTypes: ['string'],
  values: ["string 1"]
}

// string size = maximum packet size
var message_1 = {
  argTypes: ['string'],
  values: ["Etiam sapien elit, consequat eget, tristique non, venenatis quis, ante. Etiam bibendum elit eget erat. Phasellus enim erat, vestibulum vel, aliquam a, posuere eu, velit. Sed ut perspiciatis unde omnis iste natus error sit voluptatem accusantium doloremque laudantium, totam rem aperiam, eaque ipsa quae ab illo inventore veritatis et quasi architecto beatae vitae dicta sunt explicabo. Quis autem vel eum iure reprehenderit qui in ea voluptate velit esse quam nihil molestiae consequatur, vel illum qui dolorem eum fugiat quo voluptas nulla pariatur? Suspendisse nisl. Vestibulum fermentum tortor id mi. Aliquam erat volutpat. Nunc auctor. Integer vulputate sem a nibh rutrum consequat. Nullam sit amet magna in magna gravida vehicula. In sem justo, commodo ut, suscipit at, pharetra vitae, orci. Fusce suscipit libero eget elit. Nullam eget nisl. Ut enim ad minima veniam, quis nostrum exercitationem ullam corporis suscipit laboriosam, nisi ut aliquid ex ea commodi consequatur? Nullam sit amet magna in magna gravida vehicula. Duis ante orci, molestie vitae vehicula venenatis, tincidunt ac pede. Cum sociis natoque penatibus et magnis dis parturient montes, nascetur ridiculus mus. Suspendisse nisl. Itaque earum rerum hic tenetur a sapiente delectus, ut aut reiciendis voluptatibus maiores alias consequatur aut perferendis doloribus asperiores repellat. Integer in sapien. Phasellus enim erat, vestibulum vel, aliquam a, posuere eu, velit. Neque porro quisquam est, qui dolorem ipsum quia dolor sit amet, consectetur, adipisci velit, sed quia non numquam eius modi tempora incidunt ut labore et dolore magnam aliquam q"]
}

// string size > maximum packet size
var message_2 = {
  argTypes: ['string'],
  values: ["Lorem ipsum dolor sit amet, consectetuer adipiscing elit. Integer imperdiet lectus quis justo. Praesent dapibus. Duis risus. Mauris suscipit, ligula sit amet pharetra semper, nibh ante cursus purus, vel sagittis velit mauris vel metus. Duis pulvinar. Suspendisse sagittis ultrices augue. Mauris tincidunt sem sed arcu. Integer pellentesque quam vel velit. Curabitur vitae diam non enim vestibulum interdum. Integer in sapien. Etiam egestas wisi a erat. Suspendisse nisl. Cum sociis natoque penatibus et magnis dis parturient montes, nascetur ridiculus mus. Donec quis nibh at felis congue commodo. Etiam dui sem, fermentum vitae, sagittis id, malesuada in, quam. Donec quis nibh at felis congue commodo. In convallis. Nunc auctor. Nullam at arcu a est sollicitudin euismod. Vivamus porttitor turpis ac leo. Ut tempus purus at lorem. Neque porro quisquam est, qui dolorem ipsum quia dolor sit amet, consectetur, adipisci velit, sed quia non numquam eius modi tempora incidunt ut labore et dolore magnam aliquam quaerat voluptatem. Etiam quis quam. Phasellus et lorem id felis nonummy placerat. Aliquam erat volutpat. Class aptent taciti sociosqu ad litora torquent per conubia nostra, per inceptos hymenaeos. Quis autem vel eum iure reprehenderit qui in ea voluptate velit esse quam nihil molestiae consequatur, vel illum qui dolorem eum fugiat quo voluptas nulla pariatur? Duis bibendum, lectus ut viverra rhoncus, dolor nunc faucibus libero, eget facilisis enim ipsum id lacus. Nullam sapien sem, ornare ac, nonummy non, lobortis a enim. Nullam faucibus mi quis velit. Morbi leo mi, nonummy eget tristique non, rhoncus non leo. Aliquam id dolor. Cras pede libero, dapibus nec, pretium sit amet, tempor quis. Etiam dui sem, fermentum vitae, sagittis id, malesuada in, quam. Fusce tellus. Fusce dui leo, imperdiet in, aliquam sit amet, feugiat eu, orci. In laoreet, magna id viverra tincidunt, sem odio bibendum justo, vel imperdiet sapien wisi sed libero. Curabitur ligula sapien, pulvinar a vestibulum quis, facilisis vel sapien. Fusce dui leo, imperdiet in, aliquam sit amet, feugiat eu, orci. Nunc dapibus tortor vel mi dapibus sollicitudin. Pellentesque habitant morbi tristique senectus et netus et malesuada fames ac turpis egestas."]
}                     
                      
// empty string
var message_3 = {
  argTypes: ['string'],
  values: [""]
}

function execute(action) {
    out("Test Script: " + action.getName());
   
   // prepare some messages
    var s1 = serialize(message_0).toString();
    var s2 = serialize(message_2).toString();
       
   while(1) {
   
      out("***************************");
      out("* STARTING ALL TESTS");
      out("***************************");
   
      /*
       *   MESSAGES
       */
      out("message - normal string");
      mqttManager.publish("005000263136510236363332/m_in/test_msg_str", serialize(message_0));
      Thread.sleep(1000);
      
      out("message - string size = maximum packet size");
      mqttManager.publish("005000263136510236363332/m_in/test_msg_str", serialize(message_1));
      Thread.sleep(1000);
      
      out("message - string size > maximum packet size");
      mqttManager.publish("005000263136510236363332/m_in/test_msg_str", serialize(message_2));
      Thread.sleep(1000);
      
      out("message - empty string");
      mqttManager.publish("005000263136510236363332/m_in/test_msg_str", serialize(message_3));
      Thread.sleep(1000);
      
      out("message - empty message");
      mqttManager.publish("005000263136510236363332/m_in/test_msg_str", "");
      Thread.sleep(1000);
      
      /*
       *   ANALOG
       */
      out("analog - some standard value");
      mqttManager.publish("005000263136510236363332/a_in/test_anal", "1.1234");
      Thread.sleep(1000);
      
      out("analog - empty message");
      mqttManager.publish("005000263136510236363332/a_in/test_anal", "");
      Thread.sleep(1000);
      
      out("analog - long message (overflow)");
      mqttManager.publish("005000263136510236363332/a_in/test_anal", "Etiam sapien elit, consequat eget, tristique non, venenatis quis, ante.");
      Thread.sleep(1000);
      
      /*
       *   DIGITAL
       */
      out("digital - false");
      mqttManager.publish("005000263136510236363332/d_in/test_dig", "0");
      Thread.sleep(1000);
      
      out("digital - true");
      mqttManager.publish("005000263136510236363332/d_in/test_dig", "1");
      Thread.sleep(1000);
      
      out("digital - other - should be true");
      mqttManager.publish("005000263136510236363332/d_in/test_dig", "A");
      Thread.sleep(1000);
      
      out("digital - empty message");
      mqttManager.publish("005000263136510236363332/d_in/test_dig", "");
      Thread.sleep(1000);
      
      out("digital - long message (overflow)");
      mqttManager.publish("005000263136510236363332/d_in/test_dig", "Etiam sapien elit, consequat eget, tristique non, venenatis quis, ante.");
      Thread.sleep(1000);
      
      /*
       *   OVERFLOW
       */
      out("shitstorm of 1000 digital messages");
      for (i = 0; i < 1000; i++) { 
        mqttManager.publish("005000263136510236363332/d_in/test_dig", "0");
        Thread.sleep(1);
      } 
      
      out("waiting 10s to settle down");
      Thread.sleep(10000);
      
      out("shitstorm of 1000 standard size messages");
      for (i = 0; i < 1000; i++) {
        mqttManager.publish("005000263136510236363332/m_in/test_msg_str", s1);
      }
      
      out("waiting 10s to settle down");
      Thread.sleep(10000);
      
      out("shitstorm of 1000 very large messages");
      for (i = 0; i < 1000; i++) {
        mqttManager.publish("005000263136510236363332/m_in/test_msg_str", s2);
      }
      
      out("waiting 10s to settle down");
      Thread.sleep(10000);
      
   }
   
   
   
   action.setExitCode(0);
   action.setResultText("done.");
   out("Test Script: Done");
   return action;
}

function out(message){
    output.print(message);
}

function uuid() {
  return 'xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx'.replace(/[xy]/g, function (c) {
      // tslint:disable-next-line:no-bitwise
      var r = Math.random() * 16 | 0, v = c === 'x' ? r : (r & 0x3 | 0x8);
      return v.toString(16);
  });
}

var BYZANCE_PROTOCOL_VERSION_1 = 0x01;
var BYZANCE_PROTOCOL_NO_TYPE = 0x00;
var BYZANCE_PROTOCOL_BOOL_TYPE = 0x01;
var BYZANCE_PROTOCOL_INT_TYPE = 0x02;
var BYZANCE_PROTOCOL_FLOAT_TYPE = 0x03;
var BYZANCE_PROTOCOL_STRING_TYPE = 0x04;        

function serialize(source) {
    try {
        if (source.argTypes.length > 8) {
            return null;
        }
        if (source.argTypes.length !== source.values.length) {
            return null;
        }
        var buf = new ArrayBuffer(10000);
        var view = new DataView(buf);

        view.setInt8(0, BYZANCE_PROTOCOL_VERSION_1);
        view.setInt8(1, (typeToNumber(source.argTypes[0]) << 4) | typeToNumber(source.argTypes[1]));
        view.setInt8(2, (typeToNumber(source.argTypes[2]) << 4) | typeToNumber(source.argTypes[3]));
        view.setInt8(3, (typeToNumber(source.argTypes[4]) << 4) | typeToNumber(source.argTypes[5]));
        view.setInt8(4, (typeToNumber(source.argTypes[6]) << 4) | typeToNumber(source.argTypes[7]));
        var pointer = 5;
        for (var i = 0; i < source.values.length; i++) {
            var type = typeToNumber(source.argTypes[i]);
            var value = source.values[i];
            switch (type) {
                case BYZANCE_PROTOCOL_BOOL_TYPE:
                    if (pointer > buf.length) {
                        out('sourceSerializer::serialize - attempt to write out of range of the buffer');
                        return null;
                    }
                    view.setInt8(value ? 0x01 : 0x00, pointer);
                    pointer += 1;
                    break;
                case BYZANCE_PROTOCOL_INT_TYPE:
                    if (pointer + 4 > buf.length) {
                        out('sourceSerializer::serialize - attempt to write out of range of the buffer');
                        return null;
                    }

                    view.setInt32(value, pointer);
                    pointer += 4;
                    break;
                case BYZANCE_PROTOCOL_FLOAT_TYPE:
                    if (pointer + 4 > buf.length) {
                        out('sourceSerializer::serialize - attempt to write out of range of the buffer');
                        return null;
                    }
                    view.setFloat32(value, pointer);
                    pointer += 4;
                    break;
                case BYZANCE_PROTOCOL_STRING_TYPE:
                    for (var ch = 0; ch < value.length; ch++) {
                        if (pointer > buf.length) {
                            out('sourceSerializer::serialize - attempt to write out of range of the buffer');
                            return null;
                        }
                        var ascii = value.charCodeAt(ch);
                        if (ascii < 32 || ascii > 126) {
                            ascii = 42;
                        }
                        view.setInt8(pointer, ascii);
                        ++pointer;
                    }
                    view.setInt8(pointer, 0);
                    ++pointer;
                    break;
                default:
                    return null;
            }
        }
        
        var buffer = buf.slice(0, pointer);
        
        var output = '';
        for (var i = 0; i<pointer; ++i) {
            output += String.fromCharCode(view.getInt8(i));
        }
        
        //out(output);
        
        return output;
    }
    catch (exc) {
        out('sourceSerializer::serialize - Invalid source:', JSON.stringify(source), exc.toString());
        return null;
    }

}


function typeToNumber(type) {
    switch (type) {
        case 'boolean':
            return BYZANCE_PROTOCOL_BOOL_TYPE;
        case 'integer':
            return BYZANCE_PROTOCOL_INT_TYPE;
        case 'float':
            return BYZANCE_PROTOCOL_FLOAT_TYPE;
        case 'string':
            return BYZANCE_PROTOCOL_STRING_TYPE;
    }
    return BYZANCE_PROTOCOL_NO_TYPE;
}