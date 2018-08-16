var Thread = Java.type("java.lang.Thread");

// normal string
var message_0 = {
  argTypes: ['string'],
  values: ["string 1"]
}

// string size = maximum packet size
var message_1 = {
  argTypes: ['integer'],
  values: ["789"]
}







function execute(action) {
    out("Test Script: " + action.getName());
   

    // CLV_v2  003400463136510236363332/#   
    for (var k = 0; k < 25000; k++) {
    

        set_changer_range(2, 6);
        Thread.sleep(300);
        set_changer_period(12000); 
        //start_calib();
        Thread.sleep(3000); 
        
        backlight_active(0);
        Thread.sleep(5000); 
        backlight_active(1); 
        Thread.sleep(10000); 
    }
    
    
    action.setExitCode(0);
    action.setResultText("done.");
    out("Test Script: Done");
    return action;
}


function backlight_active(active){
  mqttManager.publish("003400463136510236363332/d_in/backlight_active",  active);
  return 0;
}

function start_calib(){
  mqttManager.publish("003400463136510236363332/d_in/roller_start_calibration",  1);
  return 0;
}

function set_changer_period(changer_periode){
  mqttManager.publish("003400463136510236363332/a_in/roller_period",  changer_periode);
  return 0;
}

function set_changer_range(start_poster, end_poster){
  var arg1 = {
    argTypes: 'integer',
   values: ["1"]
  }
  arg1.values = start_poster;
  
  var arg2 = {
     argTypes: 'integer',
   values: ["1"]
  }
  arg2.values = end_poster;
  
  mqttManager.publish("003400463136510236363332/m_in/roller_range",  serialize_two(arg1, arg2));
  return 0;
}




var BYZANCE_PROTOCOL_VERSION_1 = 0x01;
var BYZANCE_PROTOCOL_NO_TYPE = 0x00;
var BYZANCE_PROTOCOL_BOOL_TYPE = 0x01;
var BYZANCE_PROTOCOL_INT_TYPE = 0x02;
var BYZANCE_PROTOCOL_FLOAT_TYPE = 0x03;
var BYZANCE_PROTOCOL_STRING_TYPE = 0x04;        


function serialize_two() {
    try {
        var buf = new ArrayBuffer(10000);
        var view = new DataView(buf);


        view.setInt8(0, BYZANCE_PROTOCOL_VERSION_1);
        
        if(arguments.length == 1){
            view.setInt8(1, (typeToNumber(arguments[0].argTypes) << 4) | 0);
        }  else if(arguments.length == 2){
            view.setInt8(1, (typeToNumber(arguments[0].argTypes) << 4) | typeToNumber(arguments[1].argTypes));
        } else{
           out("TODO: vice argumentu");
        }
        //view.setInt8(1, (typeToNumber(arguments[0].argTypes) << 4) | typeToNumber(arguments[1].argTypes));
        /*view.setInt8(2, (typeToNumber(arguments[2].argTypes) << 4) | typeToNumber(arguments[3].argTypes));
        view.setInt8(3, (typeToNumber(arguments[4].argTypes) << 4) | typeToNumber(arguments[5].argTypes));
        view.setInt8(4, (typeToNumber(arguments[6].argTypes) << 4) | typeToNumber(arguments[7].argTypes));  */
        var pointer = 5;
       
        
        out("Data arguments count=" + arguments.length);  
        for (var i = 0; i < arguments.length; i++) {
            var type = typeToNumber(arguments[i].argTypes);
            var type_string = arguments[i].argTypes;
            var value = arguments[i].values; 
             
            out("Type " + type_string + "(" + type + "):   " + value);
  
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
    
                        view.setInt32(pointer, value);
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
        for (var i = 0; i < pointer; ++i) {
            output += String.fromCharCode(view.getInt8(i));
        } 
 
        return output;
                  
    }
    catch (exc) {
        out('sourceSerializer::serialize2 - Invalid source:', JSON.stringify(arguments), exc.toString());
        return null;
    }
}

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
        view.setInt8(1, 0x22);  //(typeToNumber(source.argTypes[0]) << 4) | typeToNumber(source.argTypes[1]));
        view.setInt8(2, (typeToNumber(source.argTypes[2]) << 4) | typeToNumber(source.argTypes[3]));
        view.setInt8(3, (typeToNumber(source.argTypes[4]) << 4) | typeToNumber(source.argTypes[5]));
        view.setInt8(4, (typeToNumber(source.argTypes[6]) << 4) | typeToNumber(source.argTypes[7]));
        var pointer = 5;
        
        
        out("source.values.length=" + source.values.length);   
        out("source.argTypes.length=" + arguments.length);
    
                                                            
       // for (var i = 0; i < source.values.length; i++) {
       for (var i = 0; i < arguments.length; i++) {
        
          out("argTypes=" + arguments[i].argTypes);
          out("valuesh=" + arguments[i].values);
        
            /*var type = typeToNumber(source.argTypes[i]);
            var value = source.values[i];    */
            var type = typeToNumber(arguments[i].argTypes);
            var value = arguments[i].values; 
         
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

                    view.setInt32(pointer, value);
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


function out(message){
  output.print(message);
}